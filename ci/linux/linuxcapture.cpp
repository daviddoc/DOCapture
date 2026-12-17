#include "capture.h"
#include "kdecapture.h"
#include "rapid.h"
#include <QtTest>

class FakeKWin : public QObject, protected QDBusContext {
  Q_OBJECT
  Q_CLASSINFO("D-Bus Interface","org.kde.KWin.ScreenShot2")
  QVariantMap pixels(QDBusUnixFileDescriptor fd,QString output,const QVariantMap &options){
    last=output;
    pointer=options.value("include-cursor").toBool();
    if(cancel){
      sendErrorReply("org.kde.KWin.ScreenShot2.Error.Cancelled","cancel");
      return {};
    }
    QImage im(8,6,QImage::Format_ARGB32);
    im.fill(Qt::cyan);
    if(::write(fd.fileDescriptor(),im.constBits(),im.sizeInBytes())!=im.sizeInBytes()) return {};
    return {{"screen",output},{"type","raw"},{"width",8},{"height",6},
            {"stride",badStride?4:32},{"format",int(im.format())}};
  }
public:
  QString last;
  bool pointer=false,cancel=false,badStride=false;
public slots:
  QVariantMap CaptureActiveScreen(QVariantMap o,QDBusUnixFileDescriptor fd){return pixels(fd,"active",o);}
  QVariantMap CaptureScreen(QString name,QVariantMap o,QDBusUnixFileDescriptor fd){return pixels(fd,name,o);}
  QVariantMap CaptureWorkspace(QVariantMap o,QDBusUnixFileDescriptor fd){return pixels(fd,"all",o);}
};

class FakePortal : public QObject, protected QDBusContext {
  Q_OBJECT
  Q_CLASSINFO("D-Bus Interface","org.freedesktop.portal.Screenshot")
public:
  int calls=0;
  bool interactive=false,cancel=false;
  QTemporaryDir tmp;
public slots:
  QDBusObjectPath Screenshot(QString,QVariantMap options){
    ++calls;
    interactive=options.value("interactive").toBool();
    auto bus=connection();
    auto path=QString("/org/freedesktop/portal/desktop/request/")+
      message().service().mid(1).replace('.','_')+"/"+options.value("handle_token").toString();
    QTimer::singleShot(30,this,[this,bus,path]{
      auto file=tmp.filePath("sample.png");
      QImage frame(10,8,QImage::Format_RGB32);
      frame.fill(Qt::yellow);
      frame.save(file);
      auto signal=QDBusMessage::createSignal(path,"org.freedesktop.portal.Request","Response");
      signal<<uint(cancel?1:0)<<QVariantMap{{"uri",QUrl::fromLocalFile(file).toString()}};
      bus.send(signal);
    });
    return QDBusObjectPath(path);
  }
};

class LinuxTests : public QObject {
  Q_OBJECT
private slots:
  void routes(){
    auto bus=QDBusConnection::connectToBus(QDBusConnection::SessionBus,"fake");
    FakeKWin kwin;
    FakePortal portal;
    QVERIFY(bus.registerService("org.freedesktop.portal.Desktop"));
    QVERIFY(bus.registerObject("/org/freedesktop/portal/desktop",&portal,QDBusConnection::ExportAllSlots));
    Capture cap(this);
    QSignalSpy spy(&cap,&Capture::ready);
    cap.grab(nullptr,false);
    QTRY_COMPARE(spy.size(),1);
    QCOMPARE(spy.takeFirst()[0].value<QImage>().pixelColor(0,0),QColor(Qt::yellow));
    QVERIFY(!portal.interactive);
    portal.cancel=true;
    cap.grab(nullptr,false,Capture::Interactive);
    QTRY_COMPARE(spy.size(),1);
    QVERIFY(portal.interactive);
    QVERIFY(spy.takeFirst()[0].value<QImage>().isNull());
    QVERIFY(bus.registerService(KdeCapture::service));
    QVERIFY(bus.registerObject("/org/kde/KWin/ScreenShot2",&kwin,QDBusConnection::ExportAllSlots));
    cap.grab(nullptr,true);
    QTRY_COMPARE(spy.size(),1);
    QCOMPARE(spy.takeFirst()[0].value<QImage>().pixelColor(0,0),QColor(Qt::cyan));
    QCOMPARE(kwin.last,QString("active"));
    QVERIFY(kwin.pointer);
    cap.grab(nullptr,false,Capture::Desktop);
    QTRY_COMPARE(spy.size(),1);
    spy.clear();
    QCOMPARE(kwin.last,QString("all"));
    QVERIFY(!kwin.pointer);
    kwin.cancel=true;
    cap.grab(nullptr,false);
    QTRY_COMPARE(spy.size(),1);
    QVERIFY(spy.takeFirst()[0].value<QImage>().isNull());
    QCOMPARE(portal.calls,2);
    kwin.cancel=false;
    kwin.badStride=true;
    portal.cancel=false;
    cap.grab(nullptr,false);
    QTRY_COMPARE(spy.size(),1);
    QCOMPARE(spy.takeFirst()[0].value<QImage>().pixelColor(0,0),QColor(Qt::yellow));
    QCOMPARE(portal.calls,3);
    kwin.badStride=false;
    int count=0;
    auto job=new KdeCapture(this);
    job->start("DP-2",false,true,[&](QImage img,QString name,QString){
      QCOMPARE(name,QString("DP-2"));
      QVERIFY(!img.isNull());
      ++count;
    });
    QTRY_COMPARE(count,1);
    bus.unregisterService(KdeCapture::service);
    bus.unregisterService("org.freedesktop.portal.Desktop");
    QDBusConnection::disconnectFromBus("fake");
  }
  void reuse(){
    if(!qEnvironmentVariableIsSet("DOCAPTURE_TEST_VIRTUAL_SCREEN")) QSKIP("Needs Xvfb");
    QWidget window;
    window.resize(320,220);
    window.show();
    int stopped=0,received=0;
    RapidSession stream(this,[&](QString){++stopped;});
    for(int i=1;i<=2;++i){
      window.setStyleSheet(i==1?"background:red":"background:blue");
      QTest::qWait(100);
      stream.request([&](QImage image,QString why){
        QVERIFY2(!image.isNull(),qPrintable(why));
        ++received;
      });
      QTRY_COMPARE_WITH_TIMEOUT(received,i,7000);
    }
    QCOMPARE(stopped,0);
    stream.stop("test");
    QCOMPARE(stopped,1);
  }
};
QTEST_MAIN(LinuxTests)
#include "linuxcapture.moc"
