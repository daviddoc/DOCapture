#pragma once
#include <QtCore>

namespace Portable {
#ifdef Q_OS_WIN
inline const QString platform="windows";
#else
inline const QString platform="linux";
#endif

// Freeze the choice for the lifetime of the process, even if the drive disappears.
inline QString root(){
  static const QString path=[]{
    auto dir=QCoreApplication::applicationDirPath();
    return QFileInfo(dir+"/portable.ini").isFile()?dir:QString();
  }();
  return path;
}
inline QString local(){
#ifdef Q_OS_WIN
  return QCoreApplication::applicationDirPath()+"/config";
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
QString importProfile(const QString &source,const QString &dest,const QString &system);
bool prepare();
QString resolve(const QString &base,const QString &relative);
void remember(QSettings &cfg,const QString &path);
}
