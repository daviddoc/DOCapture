#include "portable.h"
#include <cstdio>

#define VERIFY(expr) do { if(!(expr)){fprintf(stderr,"Failed at %d: %s\n",__LINE__,#expr);return 1;} }while(false)
int main(int argc,char **argv){
  QCoreApplication app(argc,argv);
  QTemporaryDir tmp;
  VERIFY(tmp.isValid());
  auto win=tmp.filePath("Windows");
  auto linuxDir=tmp.filePath("Linux");
  auto dest=tmp.filePath("shared");
  for(auto dir:{win,linuxDir}){
    QSettings s(dir+"/capture.ini",QSettings::IniFormat);
    s.setValue("appearance/theme",dir==win?1:2);
    s.setValue("hotkey",dir==win);
    s.setValue("text/tesseract",dir+"/bin");
    if(dir==linuxDir)s.setValue("text/lang","spa");
    s.sync();
    VERIFY(s.status()==QSettings::NoError);
    QSettings preset(dir+"/studio.ini",QSettings::IniFormat);
    preset.setValue("0/v",2);
    preset.setValue("0/voice",dir==win?50:80);
    preset.setValue("0/z",42);
  }
  VERIFY(Portable::importProfile(win,dest,"windows").isEmpty());
  VERIFY(Portable::importProfile(linuxDir,dest,"linux").isEmpty());
  QSettings shared(dest+"/capture.ini",QSettings::IniFormat);
  QSettings windowsCfg(dest+"/windows.ini",QSettings::IniFormat);
  QSettings linuxCfg(dest+"/linux.ini",QSettings::IniFormat);
  QSettings studio(dest+"/studio.ini",QSettings::IniFormat);
  VERIFY(!shared.contains("hotkey") && !shared.contains("text/tesseract"));
  VERIFY(shared.value("appearance/theme").toInt()==1 && shared.value("text/lang")=="spa");
  VERIFY(windowsCfg.value("hotkey").toBool() && linuxCfg.contains("hotkey") && !linuxCfg.value("hotkey").toBool());
  VERIFY(linuxCfg.value("text/tesseract")==linuxDir+"/bin");
  VERIFY(studio.value("0/voice").toInt()==50 && studio.value("0/z").toInt()==42);
  shared.setValue("appearance/theme",3);
  VERIFY(Portable::importProfile(win,dest,"windows").isEmpty());
  VERIFY(shared.value("appearance/theme").toInt()==3);
  VERIFY(QSettings(win+"/capture.ini",QSettings::IniFormat).value("appearance/theme").toInt()==1);
  auto name=QString("projects/Lección 1.docap");
  VERIFY(QDir().mkpath(dest+"/projects"));
  QFile doc(dest+"/"+name);
  VERIFY(doc.open(QIODevice::WriteOnly));
  doc.close();
  VERIFY(!Portable::resolve(dest,name).isEmpty());
  VERIFY(Portable::resolve(dest,doc.fileName()).isEmpty());
  VERIFY(Portable::resolve(dest,"../shared/"+name).isEmpty());
  VERIFY(Portable::resolve(dest,"projects/../"+name).isEmpty());
  VERIFY(Portable::resolve(dest,"capture.ini").isEmpty());
  VERIFY(Portable::resolve(dest,"D:/"+name).isEmpty());
  VERIFY(Portable::resolve(dest,"missing.png").isEmpty());
  auto moved=tmp.filePath("Otra unidad");
  VERIFY(QDir().mkpath(moved));
  VERIFY(QDir().rename(dest+"/projects",moved+"/projects"));
  VERIFY(!Portable::resolve(moved,name).isEmpty() && Portable::resolve(dest,name).isEmpty());
  QImage img(32,16,QImage::Format_RGB32);img.fill(Qt::red);
  QString error;
  auto dir=tmp.filePath("capturas");
  auto one=Portable::saveCapture(dir,img,error);
  auto two=Portable::saveCapture(dir,img,error);
  VERIFY(!one.isEmpty() && !two.isEmpty() && one!=two && QImage(one).convertToFormat(QImage::Format_RGB32)==img && QImage(two).convertToFormat(QImage::Format_RGB32)==img);
#ifndef Q_OS_WIN
  VERIFY(!(QFileInfo(one).permissions() & (QFile::ReadGroup|QFile::ReadOther|QFile::WriteGroup|QFile::WriteOther)));
#endif
  VERIFY(Portable::saveCapture(one,img,error).isEmpty() && !error.isEmpty());
  VERIFY(Portable::saveCapture(dir,QImage(),error).isEmpty() && !error.isEmpty());
  VERIFY(QDir(dir).entryList(QDir::Files).size()==2);
  puts("PNG archives, unique names, write errors and empty images OK");
  puts("Portable profiles, migration and relocated recent documents OK");
}
