// Linux only. Dedicated sandbox for the two test processes.
#include "editor.h"
#include <QtTest>
#include <cstdlib>
int main(int argc,char **argv){
  QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
  QApplication app(argc,argv);
  app.setApplicationName("DOCapture-RecoveryTest");
  app.setQuitOnLastWindowClosed(false);
  if(app.platformName()!="offscreen")return 2;
  QTemporaryDir tmp;
  if(!tmp.isValid())return 3;
  if(!app.arguments().contains("--writer")){
    QProcess writer;
    auto env=QProcessEnvironment::systemEnvironment();
    env.insert("XDG_CONFIG_HOME",tmp.path());
    env.insert("QT_QPA_PLATFORM","offscreen");
    writer.setProcessEnvironment(env);
    writer.start(app.applicationFilePath(),QStringList{"--writer"});
    if(!writer.waitForFinished(18000)||writer.exitCode()!=42)return 4;
    qputenv("XDG_CONFIG_HOME",tmp.path().toUtf8());
    QSettings cfg(folder()+"/capture.ini",QSettings::IniFormat);cfg.setValue("recoverySeconds",0);cfg.sync();
    Editor w;
    QTimer::singleShot(50,[]{
      if(auto d=qobject_cast<QDialog*>(qApp->activeModalWidget()))d->accept();
    });
    if(!w.recover(true))return 5;
    auto c=w.findChild<Canvas*>();
    if(!c || c->doc().marks.size()!=1 || c->doc().image.pixelColor(1,1)!=QColor(Qt::cyan) || !w.windowTitle().startsWith("*"))return 6;
    QTimer driver;
    QObject::connect(&driver,&QTimer::timeout,[&]{
      auto d=qobject_cast<QFileDialog*>(app.activeModalWidget());if(!d)return;
      d->setDirectory(tmp.path());
      d->findChild<QLineEdit*>("fileNameEdit")->setText("restored.docap");
      QMetaObject::invokeMethod(d,"accept",Qt::QueuedConnection);
    });
    driver.start(100);
    for(auto a:w.findChildren<QAction*>())if(a->text()=="Guardar proyecto…"){a->trigger();break;}
    QFile f(tmp.filePath("restored.docap"));Canvas copy;
    if(!f.open(QIODevice::ReadOnly)||!copy.restore(f.readAll())||copy.renderImage()!=c->renderImage())return 7;
    if(!QDir(folder()+"/recovery").entryList({"*.docap"},QDir::Files).isEmpty())return 8;
    qInfo()<<"OK: interrupted process, restore dialog, dirty document, save, reopen, cleanup";
    return 0;
  }
  if(!folder().startsWith(QDir::tempPath()+"/"))return 11;
  QSettings cfg(folder()+"/capture.ini",QSettings::IniFormat);
  cfg.setValue("recoverySeconds",1);cfg.setValue("hotkey",false);cfg.sync();
  Editor w;w.show();
  auto c=w.findChild<Canvas*>();
  QImage bg(800,600,QImage::Format_RGB32);bg.fill(Qt::cyan);
  c->load({bg,{{Arrow,{40,70},{360,290},Qt::red,6}}});
  for(int i=0;i<80;i++){
    QTest::qWait(100);
    if(!QDir(folder()+"/recovery").entryList({"*.docap"},QDir::Files).isEmpty())std::_Exit(42);
  }
  return 9;
}
