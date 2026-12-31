#pragma once
#include <QtCore>
#include <QImage>

namespace Portable {
#ifdef Q_OS_WIN
inline const QString platform="windows";
#else
inline const QString platform="linux";
#endif

inline QString home(){
  QDir dir(QCoreApplication::applicationDirPath());
#ifdef Q_OS_WIN
  if(dir.dirName().compare("runtime",Qt::CaseInsensitive)==0 &&
     QFileInfo(QCoreApplication::applicationFilePath()).fileName().compare("DOCapture-core.exe",Qt::CaseInsensitive)==0)
    dir.cdUp();
#endif
  return dir.absolutePath();
}
// Only the application entry point enables automatic mode; unit tests and
// auxiliary executables keep their isolated profiles.
inline bool automaticMode=false,systemProfile=false;
inline void configure(bool automatic,bool system=false){
  automaticMode=automatic;systemProfile=system;
}
// Freeze the choice for the lifetime of the process, even if the drive disappears.
inline QString root(){
  static const QString path=[]{
    auto dir=home();
    if(systemProfile)return QString();
    if(QFileInfo(dir+"/portable.ini").isFile() || (automaticMode && QFileInfo(dir+"/config/shared").isDir()))return dir;
#ifdef Q_OS_WIN
    if(automaticMode)return dir;
#else
    if(automaticMode && QFileInfo(dir).isWritable())return dir;
#endif
    return QString();
  }();
  return path;
}
inline QString local(){
#ifdef Q_OS_WIN
  return home()+"/config";
#else
  return QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
#endif
}
inline QString config(){
  return root().isEmpty()?local():root()+"/config/shared";
}
inline QString recovery(){
  if(root().isEmpty())return local()+"/recovery";
  // Keep old Windows snapshots available in their original location.
  return root()+"/config/recovery"+(platform=="linux"?QString("/linux"):QString());
}
inline QString suggested(QString sub,QString name={}){
  return root().isEmpty()?name:root()+"/"+sub+"/"+name;
}
inline bool specific(const QString &key){
  static const QStringList keys={"hotkey","keyIndex","captureAction","linuxCapture",
    "text/tesseract","text/tessdata","text/pdftotext","text/pdftoppm","text/pdfimages"};
  return keys.contains(key);
}
inline QVariant get(const QSettings &cfg,const QString &key,QVariant fallback={}){
  if(root().isEmpty() || !specific(key))return cfg.value(key,fallback);
  return QSettings(config()+"/"+platform+".ini",QSettings::IniFormat).value(key,fallback);
}
inline void put(QSettings &cfg,const QString &key,QVariant value){
  if(root().isEmpty() || !specific(key))cfg.setValue(key,value);
  else QSettings(config()+"/"+platform+".ini",QSettings::IniFormat).setValue(key,value);
}
QString captureDirectory();
QString saveCapture(const QString &directory,const QImage &image,QString &error);
QString importProfile(const QString &source,const QString &dest,const QString &system);
bool prepare();
QString resolve(const QString &base,const QString &relative);
void remember(QSettings &cfg,const QString &path);
}
