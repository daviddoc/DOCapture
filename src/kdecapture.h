#pragma once
#include <QtCore>
#include <QImage>
#include <functional>
#include <memory>

namespace KdeCapture {
inline QString program() {
  if (!qEnvironmentVariableIsSet("KDE_FULL_SESSION") &&
      !qEnvironmentVariableIsSet("KDE_SESSION_VERSION") &&
      !qEnvironmentVariable("XDG_CURRENT_DESKTOP").split(':').contains("KDE", Qt::CaseInsensitive))
    return {};
  return QStandardPaths::findExecutable("spectacle", {"/usr/bin", "/usr/local/bin"});
}

inline void start(QObject *owner, const QString &exe, bool desktop, bool cursor,
                  std::function<void(QImage)> done) {
  auto dir=std::make_shared<QTemporaryDir>();
  if(!dir->isValid() || exe.isEmpty()) { done({}); return; }
  const auto path=dir->filePath("capture.png");
  auto process=new QProcess(owner);
  auto poll=new QTimer(process);
  poll->setInterval(100);
  auto finish=[process,dir,done](QImage img){
    if(process->property("completed").toBool()) return;
    process->setProperty("completed",true);
    if(process->state()!=QProcess::NotRunning) process->kill();
    dir->remove();
    process->deleteLater();
    done(img);
  };
  QObject::connect(process,&QProcess::errorOccurred,process,[finish](QProcess::ProcessError){
    finish({});
  });
  // An existing Spectacle instance may finish writing after the launcher exits.
  auto check=[path,finish,poll,tries=0]() mutable {
    QImage img;
    if(QFileInfo(path).size()>0 && img.load(path,"PNG")) {
      poll->stop();
      finish(img);
    } else if(++tries>=30) {
      poll->stop();
      finish({});
    }
  };
  QObject::connect(poll,&QTimer::timeout,process,check);
  QObject::connect(process,&QProcess::finished,process,
      [finish,poll,check](int code,QProcess::ExitStatus status) mutable {
        if(code!=0 || status!=QProcess::NormalExit){finish({});return;}
        poll->start();
        check();
      });
  QTimer::singleShot(15000,process,[finish]{finish({});});
  auto env=QProcessEnvironment::systemEnvironment();
  // Spectacle must use the system Qt and KDE libraries, even from an AppImage.
  if(env.contains("APPIMAGE") || env.contains("APPDIR")){
    env.remove("LD_LIBRARY_PATH");
    env.remove("QT_PLUGIN_PATH");
    env.remove("QT_QPA_PLATFORM_PLUGIN_PATH");
    env.remove("QML2_IMPORT_PATH");
  }
  process->setProcessEnvironment(env);
  QStringList args{"--background","--nonotify",desktop?"--fullscreen":"--current"};
  if(cursor) args<<"--pointer";
  args<<"--output"<<path;
  process->start(exe,args);
}
}
