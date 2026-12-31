#include "resident.h"
#include "formats.h"
#include "studio.h"
#include <QtNetwork>

int main(int argc, char **argv) {
  QApplication app(argc, argv);
  app.setQuitOnLastWindowClosed(false);
  app.setApplicationName("DOCapture");
  app.setDesktopFileName("docapture");
  Portable::configure(true,app.arguments().contains("--system-profile"));
#ifndef Q_OS_WIN
  if(app.arguments().contains("--install-desktop")){
    const auto root=QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    auto exe=QCoreApplication::applicationFilePath();
    if(root.isEmpty() || exe.contains(QRegularExpression(R"rx([\r\n"\\$`])rx")))return 2;
    exe.replace("%","%%");
    QFile entry(":/docapture.desktop"),icon(":/docapture.svg");
    if(!entry.open(QIODevice::ReadOnly)||!icon.open(QIODevice::ReadOnly))return 1;
    auto content=entry.readAll();
    content.replace("Exec=DOCapture","Exec=\""+exe.toUtf8()+"\"");
    auto save=[&](QString tail,const QByteArray &bytes){
      const auto path=root+tail;
      if(!QDir().mkpath(QFileInfo(path).absolutePath()))return false;
      QSaveFile file(path);
      return file.open(QIODevice::WriteOnly) && file.write(bytes)==bytes.size() && file.commit();
    };
    return save("/icons/hicolor/scalable/apps/docapture.svg",icon.readAll()) &&
           save("/applications/docapture.desktop",content)?0:1;
  }
#endif
#ifndef Q_OS_WIN
  const auto old = QDir::cleanPath(folder() + "/../DOCA-Capture/capture.ini");
  const auto current = folder() + "/capture.ini";
  if (Portable::root().isEmpty() && !app.arguments().contains("--self-test") && !app.arguments().contains("--check-interface") && QFile::exists(old) &&
      !QFile::exists(current)) {
    QDir().mkpath(folder());
    QFile::copy(old, current);
  }
#endif
  const auto args = app.arguments();
  if(args.contains("--check-portable-init")){
    const auto root=Portable::root();
    if(root.isEmpty() || !Portable::prepare())return 24;
    return QFileInfo(root+"/captures").isDir() && QFileInfo(root+"/projects").isDir() &&
      QFileInfo(root+"/config/shared").isDir() && !QFileInfo(root+"/portable.ini").exists()?0:25;
  }
  if(args.contains("--check-command-palette")){
    prepareEditor();
    Editor w(true);
    w.resize(1200,760);
    auto canvas=w.findChild<Canvas*>();
    QImage background(800,450,QImage::Format_RGB32);background.fill(Qt::white);
    canvas->load({background,{}});
    w.show();app.processEvents();
    auto action=w.findChild<QAction*>("searchCommands");
    if(!action)return 26;
    int result=27;
    QTimer::singleShot(0,&w,[&]{
      auto dialog=qobject_cast<QDialog*>(app.activeModalWidget());
      if(!dialog)return;
      auto list=dialog->findChild<QTreeWidget*>("commandResults");
      if(list && list->columnCount()==3 && list->topLevelItemCount()>20 &&
         list->header()->sectionSize(0)>0 && list->header()->sectionSize(1)>0 &&
         list->header()->sectionSize(2)>0){
        result=0;
        if(qEnvironmentVariableIsSet("DOCAPTURE_UI_PREVIEW"))
          dialog->grab().save("DOCapture-Comandos-"+QString(DOCAPTURE_VERSION)+".png");
      }
      dialog->reject();
    });
    action->trigger();
    return result;
  }
  if(args.contains("--check-portable-layout")){
    const auto root=Portable::root();
    if(root.isEmpty() || !QFileInfo(root+"/runtime/tessdata/spa.traineddata").isFile() ||
       Portable::captureDirectory()!=root+"/captures")return 20;
#ifdef Q_OS_WIN
    if(QCoreApplication::applicationDirPath()!=root+"/runtime" ||
       !QFileInfo(root+"/DOCapture.exe").isFile())return 21;
    QTemporaryDir temp;
    if(!temp.isValid())return 22;
    QSettings cfg(temp.filePath("capture.ini"),QSettings::IniFormat);
    QProcess process;
    process.start(QCoreApplication::applicationDirPath()+"/tesseract.exe",{"--version"});
    if(!process.waitForFinished(10000) || process.exitCode()!=0)return 23;
#endif
    return 0;
  }
  if(args.contains("--self-test") || args.contains("--check-interface") ||
     args.contains("--check-studio") || args.contains("--check-encoder"))prepareEditor();
  if(args.contains("--check-interface")){
    app.setFont(QFont(QFontDatabase::systemFont(QFontDatabase::FixedFont)));
    Editor w(true);
    return w.checkInterface()?0:1;
  }
  if (args.contains("--check-studio")) {
    int result=Studio::checkInterface();
    if(result) return result;
    Editor editor(true);
    editor.show();
    app.processEvents();
    editor.showStudio();
    app.processEvents();
    auto active=app.activeWindow();
    if(editor.isVisible()) return 10;
    auto windows=app.topLevelWidgets();
    for(auto window:windows)
      if(window->isVisible() && window->objectName()=="studio") active=window;
    if(!active || active->objectName()!="studio" || !active->isMaximized()) return 11;
    for(auto button:active->findChildren<QPushButton*>("space"))
      if(!button->isChecked()) button->click();
    app.processEvents();
    return editor.isVisible()?0:12;
  }
  if (args.contains("--check-encoder")) {
    QTemporaryDir tmp;
    if (!tmp.isValid())
      return 1;
    return Studio::check(tmp.filePath("test.mp4"));
  }
  if (args.contains("--check-screen")) {
    Capture cap(nullptr);
    int code = 1;
    QObject::connect(&cap, &Capture::ready, &app,
                     [&](QImage im, QString) { code = im.isNull() ? 1 : 0; });
    cap.grab(app.primaryScreen(), true);
    return code;
  }
  if(args.contains("--check-formats")) return Formats::check()?0:1;
  if (args.contains("--self-test")) {
    Editor w(true);
    w.show();
    app.processEvents();
    return w.grab().isNull() ? 1 : 0;
  }
  auto id = "doca-" + QString::fromLatin1(
                          QCryptographicHash::hash(folder().toUtf8(),
                                                   QCryptographicHash::Sha256)
                              .toHex()
                              .left(16));
  QLocalServer server;
  server.setSocketOptions(QLocalServer::UserAccessOption);
  QLockFile lock(QDir::temp().filePath(id + ".lock"));
  if (!lock.tryLock(100)) {
    QLocalSocket socket;
    socket.connectToServer(id);
    if (socket.waitForConnected(1200)) {
      socket.write(launchCommand(args,true) + "\n");
      socket.waitForBytesWritten(1000);
      return 0;
    }
    if (lock.error() == QLockFile::LockFailedError)
      return 2;
  } else {
    QLocalServer::removeServer(id);
    server.listen(id);
  }
  std::unique_ptr<QLockFile> drive;
  if(!Portable::root().isEmpty()){
    drive=std::make_unique<QLockFile>(Portable::root()+"/.docapture.lock");
    drive->setStaleLockTime(0);
    if(!drive->tryLock()){
      QMessageBox::critical(nullptr,"DOCapture portable",
        "No se puede bloquear la carpeta portable. Cierra la otra sesión y comprueba los permisos de escritura.");
      return 2;
    }
    if(!Portable::prepare())return 3;
  }
  Resident resident;
  auto invoke=[&](QByteArray c){resident.invoke(c);};
  QObject::connect(&server, &QLocalServer::newConnection, &app, [&] {
    while (auto s = server.nextPendingConnection()) {
      s->setReadBufferSize(64);
      QObject::connect(s, &QLocalSocket::disconnected, s,
                       &QObject::deleteLater);
      auto read = [&, s] {
        if (s->canReadLine()) {
          auto c = s->readLine().trimmed();
          s->disconnectFromServer();
          invoke(c);
        }
      };
      QObject::connect(s, &QLocalSocket::readyRead, s, read);
      read();
    }
  });
  invoke(launchCommand(args,false));
  return app.exec();
}
