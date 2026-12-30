#pragma once
#include <QtDBus>
#include <QImage>
#include <QSocketNotifier>
#include <QTimer>
#include <functional>
#include <cerrno>
#include <fcntl.h>
#include <unistd.h>

// Authorization remains with KWin. Receive the pixels on an anonymous pipe.
class KdeCapture final : public QObject {
  int fd=-1, width=0, height=0, stride=0;
  QSocketNotifier *reader=nullptr;
  QByteArray bytes;
  qsizetype received=0;
  QImage::Format format=QImage::Format_Invalid;
  QString screen;
  std::function<void(QImage,QString,QString)> done;
  void finish(QImage image={}, QString error={}) {
    if(!done) return;
    if(reader) reader->setEnabled(false);
    if(fd>=0){::close(fd);fd=-1;}
    auto callback=std::move(done);
    done={};
    deleteLater();
    callback(image,screen,error);
  }
  void drain() {
    while(received<bytes.size()){
      auto n=::read(fd,bytes.data()+received,qMin<qsizetype>(bytes.size()-received,262144));
      if(n>0){received+=n;continue;}
      if(n<0 && errno==EINTR) continue;
      if(n<0 && (errno==EAGAIN || errno==EWOULDBLOCK)) return;
      return finish({}, "Respuesta incompleta de KWin.");
    }
    finish(QImage(reinterpret_cast<const uchar*>(bytes.constData()),width,height,stride,format).copy());
  }
public:
  static inline const QString service="org.kde.KWin.ScreenShot2";
  explicit KdeCapture(QObject *owner):QObject(owner){}
  ~KdeCapture() override {if(fd>=0) ::close(fd);}
  void start(QString output,bool desktop,bool cursor,
             std::function<void(QImage,QString,QString)> callback,int windowMode=0) {
    done=std::move(callback);
    int fds[2];
    if(::pipe2(fds,O_CLOEXEC|O_NONBLOCK)<0) return finish({},"No se pudo abrir la captura.");
    fd=fds[0];
    QDBusUnixFileDescriptor writer;
    writer.giveFileDescriptor(fds[1]);
    QString method=windowMode==1?"CaptureActiveWindow":windowMode==2?"CaptureInteractive":desktop?"CaptureWorkspace":output.isEmpty()?"CaptureActiveScreen":"CaptureScreen";
    auto msg=QDBusMessage::createMethodCall(service,"/org/kde/KWin/ScreenShot2",service,method);
    if(windowMode==2) msg<<quint32(0);
    if(!desktop && !output.isEmpty()) msg<<output;
    msg<<QVariantMap{{"include-decoration",windowMode!=0},{"include-cursor",cursor},{"native-resolution",!desktop}}<<QVariant::fromValue(writer);
    auto w=new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(msg,windowMode==2?90000:12000),this);
    connect(w,&QDBusPendingCallWatcher::finished,this,[this,w]{
      if(!done) return;
      QDBusPendingReply<QVariantMap> reply=*w;
      w->deleteLater();
      if(reply.isError()) return finish({},reply.error().name());
      auto info=reply.value();
      width=info["width"].toInt();
      height=info["height"].toInt();
      stride=info["stride"].toInt();
      int f=info["format"].toInt();
      screen=info["screen"].toString();
      if(info["type"].toString()!="raw" || width<=0 || height<=0 ||
         width>32768 || height>32768 || stride<=0 || stride%4 ||
         qint64(stride)*height>256*1024*1024 || f<=0 || f>=QImage::NImageFormats)
        return finish({},"Formato de pantalla no compatible.");
      format=QImage::Format(f);
      QImage row(width,1,format);
      if(row.isNull() || row.bytesPerLine()>stride || row.depth()<24)
        return finish({},"Formato de píxel no compatible.");
      bytes.resize(qsizetype(stride)*height);
      reader=new QSocketNotifier(fd,QSocketNotifier::Read,this);
      connect(reader,&QSocketNotifier::activated,this,[this]{if(done) drain();});
      drain();
    });
    QTimer::singleShot(windowMode==2?93000:15000,this,[this]{finish({},"Tiempo de espera de KWin agotado.");});
  }
};
