#pragma once
#include "canvas.h"

// Serialize a shared, immutable page off the UI thread. A replacement,
// explicit save or discard invalidates even an in-flight write.
class Recovery final: public QObject {
  QThreadPool pool;
  QMutex lock;
  quint64 generation=0,last=0;
  bool pending=false;
  int slot=0;
  QString dir,session=QUuid::createUuid().toString(QUuid::Id128);
  QStringList current;
public:
  explicit Recovery(QString directory):dir(directory){pool.setMaxThreadCount(1);}
  ~Recovery() override {pool.waitForDone();}
  std::function<void(QString)> warning;
  QStringList available() const {
    QStringList paths;
    static const QRegularExpression generated("^recovery-[a-f0-9]{32}-[012][.]docap$");
    for(auto file:QDir(dir).entryInfoList({"recovery-*.docap"},QDir::Files|QDir::NoSymLinks,QDir::Time))
      if(generated.match(file.fileName()).hasMatch() && !current.contains(file.absoluteFilePath()))paths<<file.absoluteFilePath();
    return paths;
  }
  bool clear(){
    QMutexLocker guard(&lock);
    ++generation;last=0;slot=0;pending=false;
    bool ok=true;
    for(const auto &file:current)
      if(QFile::exists(file) && !QFile::remove(file))ok=false;
    current.clear();
    return ok;
  }
  void snapshot(const Page &page){
    if(page.image.isNull() || pending || last==page.revision)return;
    const auto epoch=generation;
    const auto path=QDir(dir).absoluteFilePath(QString("recovery-%1-%2.docap").arg(session).arg(slot));
    pending=true;
    if(!current.contains(path))current<<path;
    pool.start([this,epoch,path,copy=page]{
      { QMutexLocker guard(&lock);if(epoch!=generation)return; }
      auto bytes=Canvas::encode(copy);
      QSaveFile out(path);
      bool ok=!bytes.isEmpty() && QDir().mkpath(dir) && out.open(QIODevice::WriteOnly);
#ifndef Q_OS_WIN
      if(ok)ok=out.setPermissions(QFile::ReadOwner|QFile::WriteOwner);
#endif
      if(ok)ok=out.write(bytes)==bytes.size();
      {
        QMutexLocker guard(&lock);
        if(epoch!=generation)return;
        if(ok)ok=out.commit();
      }
      QMetaObject::invokeMethod(this,[this,epoch,ok,rev=copy.revision]{
        if(epoch!=generation)return;
        pending=false;
        if(ok){slot=(slot+1)%3;last=rev;}
        else if(warning)warning("No se pudo crear la copia de recuperación. Comprueba el espacio, los permisos y el tamaño.");
      },Qt::QueuedConnection);
    });
  }
};
