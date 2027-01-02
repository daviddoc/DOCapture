#include "chooser.h"
#include <QtDBus>
#include <QtWidgets>
#include <optional>

namespace Chooser {
using Pattern = QPair<uint,QString>;
using Filter = QPair<QString,QList<Pattern>>;
static const QString service="org.freedesktop.portal.Desktop";
static const QString request="org.freedesktop.portal.Request";

static bool configured(){
  auto dir=QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)+"/xdg-desktop-portal/";
  auto names=qEnvironmentVariable("XDG_CURRENT_DESKTOP").toLower().split(':',Qt::SkipEmptyParts);
  for(auto &name:names) name+="-portals.conf";
  names<<"portals.conf";
  for(const auto &name:names){
    QFile file(dir+name);
    if(!file.open(QIODevice::ReadOnly))continue;
    bool preferred=false;
    while(!file.atEnd()){
      auto line=file.readLine().trimmed();
      if(line.startsWith('['))preferred=line=="[preferred]";
      if(preferred && line.split('=').first().trimmed()=="org.freedesktop.impl.portal.FileChooser")
        return line.split('=').value(1).split(';').first().trimmed()=="docfiles";
    }
    break;
  }
  return false;
}

class Response final:public QObject {
  Q_OBJECT
public:
  QEventLoop loop;
  bool done=false;
  QVariantMap result;
public slots:
  void receive(uint code,QVariantMap values){
    done=true;
    if(code==0)result=values;
    loop.quit();
  }
};

enum Mode { Open, Many, Folder, Save };
// nullopt means that no chooser was launched. An empty list means cancellation.
static std::optional<QStringList> portal(QWidget *parent,Mode mode,const QString &title,
                                      const QString &path={},const QString &filters={},QString *selected=nullptr){
  if(!configured())return {};
  auto bus=QDBusConnection::sessionBus();
  if(!bus.isConnected())return {};
  qDBusRegisterMetaType<Pattern>();
  qDBusRegisterMetaType<QList<Pattern>>();
  qDBusRegisterMetaType<Filter>();
  qDBusRegisterMetaType<QList<Filter>>();
  const auto token="docapture"+QUuid::createUuid().toString(QUuid::Id128);
  const auto predicted="/org/freedesktop/portal/desktop/request/"+bus.baseService().mid(1).replace('.','_')+"/"+token;
  Response reply;
  auto listen=[&](QString object){
    return bus.connect(service,object,request,"Response",&reply,SLOT(receive(uint,QVariantMap)));
  };
  if(!listen(predicted))return {};
  QVariantMap opts{{"handle_token",token},{"modal",true}};
  if(mode==Many)opts["multiple"]=true;
  if(mode==Folder)opts["directory"]=true;
  if(!path.isEmpty()){
    QFileInfo file(path);
    if(mode==Save)opts["current_name"]=file.fileName();
    if(file.isAbsolute()){
      auto dir=file.isDir()?file.absoluteFilePath():file.absolutePath();
      opts["current_folder"]=QFile::encodeName(dir)+char(0);
    }
  }
  auto labels=filters.split(";;",Qt::SkipEmptyParts);
  QList<Filter> list;
  for(const auto &label:labels){
    auto start=label.lastIndexOf('(');
    if(start<0||!label.endsWith(')'))return {};
    Filter item{label.left(start).trimmed(),{}};
    for(const auto &glob:label.mid(start+1,label.size()-start-2).split(' ',Qt::SkipEmptyParts))
      item.second.append(Pattern{0,glob});
    list.append(item);
    if(selected && *selected==label)opts["current_filter"]=QVariant::fromValue(item);
  }
  if(!list.isEmpty())opts["filters"]=QVariant::fromValue(list);
  auto call=QDBusMessage::createMethodCall(service,"/org/freedesktop/portal/desktop",
      "org.freedesktop.portal.FileChooser",mode==Save?"SaveFile":"OpenFile");
  QString owner;
  if(parent && QGuiApplication::platformName()=="xcb")
    owner="x11:"+QString::number(parent->window()->winId(),16);
  call<<owner<<title<<opts;
  QDBusServiceWatcher watcher(service,bus,QDBusServiceWatcher::WatchForUnregistration);
  QObject::connect(&watcher,&QDBusServiceWatcher::serviceUnregistered,&reply,[&]{reply.receive(1,{});});
  QDBusReply<QDBusObjectPath> handle=bus.call(call,QDBus::Block,5000);
  if(!handle.isValid()){
    if(handle.error().type()==QDBusError::NoReply)return QStringList{};
    return {};
  }
  if(handle.value().path()!=predicted && !listen(handle.value().path()))return QStringList{};
  if(!reply.done)reply.loop.exec(QEventLoop::ExcludeUserInputEvents);
  QStringList files;
  for(const auto &uri:reply.result.value("uris").toStringList()){
    const QUrl url(uri);
    if(!url.isLocalFile() || !QDir::isAbsolutePath(url.toLocalFile())){
      QMessageBox::warning(parent,title,"Elige un archivo en una carpeta local.");
      return QStringList{};
    }
    files<<url.toLocalFile();
  }
  if(selected && !files.isEmpty() && reply.result.contains("current_filter")){
    int i=list.indexOf(qdbus_cast<Filter>(reply.result["current_filter"]));
    if(i>=0)*selected=labels.at(i);
  }
  return files;
}
QString getOpenFileName(QWidget *p,const QString &t,const QString &d,const QString &f){
  auto result=portal(p,Open,t,d,f);
  return result?result->value(0):QFileDialog::getOpenFileName(p,t,d,f);
}
QStringList getOpenFileNames(QWidget *p,const QString &t,const QString &d,const QString &f){
  auto result=portal(p,Many,t,d,f);
  return result?*result:QFileDialog::getOpenFileNames(p,t,d,f);
}
QString getSaveFileName(QWidget *p,const QString &t,const QString &d,const QString &f,QString *s){
  auto result=portal(p,Save,t,d,f,s);
  return result?result->value(0):QFileDialog::getSaveFileName(p,t,d,f,s);
}
QString getExistingDirectory(QWidget *p,const QString &t){
  auto result=portal(p,Folder,t);
  return result?result->value(0):QFileDialog::getExistingDirectory(p,t);
}
}
#include "chooser.moc"
