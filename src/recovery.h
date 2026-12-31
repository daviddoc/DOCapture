#pragma once
#include "canvas.h"
#include <optional>

// Serialize a shared, immutable page off the UI thread. A replacement,
// explicit save or discard invalidates even an in-flight write.
class Recovery final: public QObject {
  QThreadPool pool;
  mutable QMutex lock;
  quint64 generation=0,last=0;
  bool pending=false;
  std::optional<Page> latest;
  int slot=0;
  QString dir,session=QUuid::createUuid().toString(QUuid::Id128);
  QStringList current;
public:
  explicit Recovery(QString directory):dir(directory){pool.setMaxThreadCount(1);}
  ~Recovery() override {pool.waitForDone();}
  std::function<void(QString)> warning;
  bool writing() const {
    QMutexLocker guard(&lock);
    return pending;
  }
  QStringList available() const {
    QMutexLocker guard(&lock);
    QStringList paths;
    static const QRegularExpression generated("^recovery-[a-f0-9]{32}-[012][.]docap$");
    for(auto file:QDir(dir).entryInfoList({"recovery-*.docap"},QDir::Files|QDir::NoSymLinks,QDir::Time))
      if(generated.match(file.fileName()).hasMatch() && !current.contains(file.absoluteFilePath()))paths<<file.absoluteFilePath();
    return paths;
  }
  bool clear(){
    QMutexLocker guard(&lock);
    ++generation;last=0;slot=0;pending=false;latest.reset();
    bool ok=true;
    for(const auto &file:current)
      if(QFile::exists(file) && !QFile::remove(file))ok=false;
    current.clear();
    return ok;
  }
  void snapshot(const Page &page){
    if(page.image.isNull())return;
    QMutexLocker guard(&lock);
    // Keep at most one waiting page, including undo to a previous revision.
    if(pending){latest=page;return;}
    if(last==page.revision)return;
    pending=true;
    pool.start([this,epoch=generation,copy=page]() mutable {
      for(;;){
        const auto bytes=Canvas::encode(copy);
        bool ok=false;
        // A Windows reader can deny replacement of the oldest copy. Only
        // retry occupied slots. Never retry a failed write on a full disk.
        for(int attempt=0;attempt<3 && !bytes.isEmpty();++attempt){
          QString path;
          {
            QMutexLocker guard(&lock);
            if(epoch!=generation)return;
            path=QDir(dir).absoluteFilePath(QString("recovery-%1-%2.docap").arg(session).arg(slot));
          }
          QSaveFile out(path);
          if(!QDir().mkpath(dir))break;
          if(out.open(QIODevice::WriteOnly)){
#ifndef Q_OS_WIN
            if(!out.setPermissions(QFile::ReadOwner|QFile::WriteOwner))break;
#endif
            if(out.write(bytes)!=bytes.size())break;
            QMutexLocker guard(&lock);
            if(epoch!=generation)return;
            if(out.commit()){
              if(!current.contains(path))current<<path;
              slot=(slot+1)%3;
              ok=true;
              break;
            }
          }
          QMutexLocker guard(&lock);
          if(epoch!=generation)return;
          if(!current.contains(path) || !QFileInfo::exists(path))break;
          slot=(slot+1)%3;
        }
        {
          QMutexLocker guard(&lock);
          if(epoch!=generation)return;
          if(ok)last=copy.revision;
          else QMetaObject::invokeMethod(this,[this,epoch]{
            if(epoch==generation && warning)
              warning("No se pudo crear la copia de recuperación. Comprueba el espacio, los permisos y el tamaño.");
          },Qt::QueuedConnection);
          // Drain before leaving the worker, even during shutdown without an event loop.
          if(!latest || (ok && last==latest->revision)){
            latest.reset();pending=false;return;
          }
          copy=std::move(*latest);
          latest.reset();
        }
      }
    });
  }
};
