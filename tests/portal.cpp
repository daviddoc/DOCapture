#include "chooser.h"
#include <QtDBus>
#include <QtWidgets>

class FakePortal: public QObject, protected QDBusContext {
  Q_OBJECT
  Q_CLASSINFO("D-Bus Interface","org.freedesktop.portal.FileChooser")
  QDBusObjectPath answer(const QVariantMap &options, bool save){
    QString path="/org/freedesktop/portal/desktop/request/"+message().service().mid(1).replace('.','_')+"/"+options.value("handle_token").toString();
    QVariantMap result;
    if(save && options.value("current_name")=="foto" &&
       options.value("current_folder").toByteArray()==QByteArray("/tmp\0",5) &&
       options.value("filters").value<QDBusArgument>().currentSignature()=="a(sa(us))"){
      result["uris"]=QStringList{"file:///tmp/mi%20foto.jpg"};
      result["current_filter"]=options.value("current_filter");
    }else if(options.value("multiple").toBool()){
      result["uris"]=QStringList{"file:///tmp/a","file:///tmp/b"};
    }
    QTimer::singleShot(5,this,[=]{
      auto signal=QDBusMessage::createSignal(path,"org.freedesktop.portal.Request","Response");
      signal<<uint(result.isEmpty())<<result;
      QDBusConnection::sessionBus().send(signal);
    });
    return QDBusObjectPath(path);
  }
public slots:
  QDBusObjectPath OpenFile(QString,QString,QVariantMap options){return answer(options,false);}
  QDBusObjectPath SaveFile(QString,QString,QVariantMap options){return answer(options,true);}
};
int main(int argc,char **argv){
  QApplication app(argc,argv);
  if(app.arguments().contains("--service")){
    FakePortal fake;
    auto bus=QDBusConnection::sessionBus();
    if(!bus.registerObject("/org/freedesktop/portal/desktop",&fake,QDBusConnection::ExportAllSlots)
       || !bus.registerService("org.freedesktop.portal.Desktop"))return 1;
    puts("ready");fflush(stdout);
    return app.exec();
  }
  QTemporaryDir tmp;
  if(!tmp.isValid() || !QDir(tmp.path()).mkdir("xdg-desktop-portal"))return 2;
  qputenv("XDG_CONFIG_HOME",tmp.path().toUtf8());
  qputenv("XDG_CURRENT_DESKTOP","KDE");
  QFile config(tmp.filePath("xdg-desktop-portal/kde-portals.conf"));
  if(!config.open(QIODevice::WriteOnly))return 3;
  config.write("[preferred]\norg.freedesktop.impl.portal.FileChooser=docfiles;kde\n");
  config.close();
  QProcess server;
  server.start(app.applicationFilePath(),QStringList{"--service"});
  if(!server.waitForReadyRead(5000))return 4;
  QString filter="JPEG (*.jpg *.jpeg)";
  auto name=Chooser::getSaveFileName(nullptr,"Guardar","/tmp/foto","PNG (*.png);;JPEG (*.jpg *.jpeg)",&filter);
  auto files=Chooser::getOpenFileNames(nullptr,"Abrir",{},"Todos (*)");
  auto cancelled=Chooser::getOpenFileName(nullptr,"Cancelar");
  server.terminate();
  server.waitForFinished();
  return name=="/tmp/mi foto.jpg" && filter=="JPEG (*.jpg *.jpeg)" &&
         files==QStringList{"/tmp/a","/tmp/b"} && cancelled.isEmpty()?0:5;
}
#include "portal.moc"
