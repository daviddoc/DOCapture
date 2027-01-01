#include "portable.h"
#include "models.h"
#include <QMessageBox>

namespace Portable {
QString captureDirectory(){
  if(!root().isEmpty())return root()+"/captures";
#ifdef Q_OS_WIN
  return home()+"/captures";
#else
  return {};
#endif
}
QString saveCapture(const QString &directory,const QImage &image,QString &error){
  error.clear();
  if(image.isNull() || directory.isEmpty() || !QDir().mkpath(directory)){
    error="No se pudo preparar la carpeta de capturas.";
    return {};
  }
  const auto name="Captura-"+QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss-zzz")+
    "-"+QUuid::createUuid().toString(QUuid::Id128).left(12)+".png";
  QSaveFile file(QDir(directory).filePath(name));
  if(!file.open(QIODevice::WriteOnly) ||
#ifndef Q_OS_WIN
     !file.setPermissions(QFile::ReadOwner|QFile::WriteOwner) ||
#endif
     !image.save(&file,"PNG") || !file.commit()){
    error="No se pudo guardar la captura en "+directory;
    return {};
  }
  return file.fileName();
}
QString importProfile(const QString &source,const QString &dest,const QString &system){
  QSettings old(source+"/capture.ini",QSettings::IniFormat);
  QSettings shared(dest+"/capture.ini",QSettings::IniFormat);
  QSettings machine(dest+"/"+system+".ini",QSettings::IniFormat);
  QSettings studio(source+"/studio.ini",QSettings::IniFormat);
  QSettings profiles(dest+"/studio.ini",QSettings::IniFormat);
  for(auto settings:{&old,&shared,&machine,&studio,&profiles}){
    QFileInfo file(settings->fileName());
    if((file.exists() && (!file.isFile() || !file.isReadable())) || settings->status()!=QSettings::NoError)
      return "No se puede leer "+file.filePath();
  }
  // Import only catalogued files, with the same atomic verification as manual installs.
  if(QFileInfo(source+"/ocr").isDir()){
    for(const auto &model:Models::catalog()){
      QFile file(model.path(old));
      if(!file.exists() || QFile::exists(model.path(shared)))continue;
      if(!file.open(QIODevice::ReadOnly))return "No se puede leer "+file.fileName();
      auto error=Models::install(model,shared,file);
      if(!error.isEmpty())return model.code+" · "+error;
    }
  }
  for(const auto &key:old.allKeys()){
    auto &target=specific(key)?machine:shared;
    if(!target.contains(key) && !key.startsWith("portable/"))target.setValue(key,old.value(key));
  }
  const auto existing=profiles.childGroups();
  for(const auto &key:studio.allKeys()){
    // Treat a saved Studio preset as a unit.
    if(!existing.contains(key.section('/',0,0)) && !profiles.contains(key))
      profiles.setValue(key,studio.value(key));
  }
  for(auto settings:{&shared,&machine,&profiles}){
    settings->sync();
    if(settings->status()!=QSettings::NoError)return "No se pudo guardar "+settings->fileName();
  }
  return {};
}

bool prepare(){
  if(root().isEmpty())return true;
  auto fail=[](QString message){
    QMessageBox::critical(nullptr,"DOCapture portable",message+"\nSe conservan los perfiles originales.");
    return false;
  };
  for(auto dir:{config(),recovery(),suggested("projects"),suggested("captures")}){
    QTemporaryFile probe(dir+"/.docapture-XXXXXX");
    if(!QDir().mkpath(dir) || !probe.open())return fail("Se necesita permiso de escritura en "+dir);
  }
  QSettings state(config()+"/migration.ini",QSettings::IniFormat);
  auto migrate=[&](QString system,QString source,bool ask){
    if(state.value(system,false).toBool())return true;
    if(QFile::exists(source+"/capture.ini") || QFile::exists(source+"/studio.ini") ||
       QFileInfo(source+"/ocr").isDir()){
      bool copy=!ask || QMessageBox::question(nullptr,"DOCapture portable",
        "¿Copiar los ajustes y modelos OCR de este usuario de Linux a la carpeta portable?\n"
        "Se respetarán los valores ya guardados. Las recuperaciones personales quedan en este equipo.",
        QMessageBox::Yes|QMessageBox::No,QMessageBox::No)==QMessageBox::Yes;
      if(copy){
        auto error=importProfile(source,config(),system);
        if(!error.isEmpty())return fail(error);
      }
    }
    state.setValue(system,true);
    state.sync();
    return state.status()==QSettings::NoError || fail("No se pudo registrar la migración.");
  };
  if(!migrate("windows",root()+"/config",false))return false;
#ifndef Q_OS_WIN
  if(!migrate("linux",local(),true))return false;
#endif
  return true;
}

QString resolve(const QString &base,const QString &relative){
  if(base.isEmpty() || relative.isEmpty() || relative.contains(':') || relative.contains('\\')
     || !QDir::isRelativePath(relative) || QDir::cleanPath(relative)!=relative
     || relative.startsWith("../"))return {};
  QFileInfo file(QDir(base).filePath(relative));
  auto canonical=QDir(base).canonicalPath();
  if(canonical.isEmpty() || !file.isFile() || !file.canonicalFilePath().startsWith(canonical+"/"))return {};
  static const QStringList allowed={"docap","docacap","pdf","png","jpg","jpeg","bmp","webp","heic","heif"};
  return allowed.contains(file.suffix().toLower())?file.absoluteFilePath():QString();
}
void remember(QSettings &cfg,const QString &path){
  if(root().isEmpty())return;
  auto relative=QDir(root()).relativeFilePath(QFileInfo(path).absoluteFilePath());
  if(resolve(root(),relative).isEmpty())return;
  auto files=cfg.value("portable/recent").toStringList();
  files.removeAll(relative);
  files.prepend(relative);
  cfg.setValue("portable/recent",files.mid(0,8));
}
}
