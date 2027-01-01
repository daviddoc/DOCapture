#include "recovery.h"
#include <cstdlib>
#include <cstdio>
#ifdef Q_OS_WIN
#include <windows.h>
#endif

#define VERIFY(x) do { if(!(x)){fprintf(stderr,"Failed at %d: %s\n",__LINE__,#x);return 1;} }while(false)

static QByteArray readFile(const QString &path){
  QFile in(path);
  return in.open(QIODevice::ReadOnly)?in.readAll():QByteArray();
}

int main(int argc,char **argv){
  QApplication app(argc,argv);
  if(app.arguments().contains("--interrupt")){
    QSaveFile file(app.arguments().last());
    if(!file.open(QIODevice::WriteOnly) || file.write("partial")!=7 || !file.flush())return 2;
    std::_Exit(42);
  }
  QTemporaryDir tmp;
  VERIFY(tmp.isValid());
  QImage bg(400,200,QImage::Format_RGB32);
  bg.fill(Qt::white);
  Page page{bg,{}};
  const auto file=tmp.filePath("original.docap");
  auto original=Canvas::encode(page);
  VERIFY(!original.isEmpty());
  QSaveFile saved(file);
  VERIFY(saved.open(QIODevice::WriteOnly) && saved.write(original)==original.size() && saved.commit());
  QProcess child;
  child.start(app.applicationFilePath(),{"-platform","offscreen","--interrupt",file});
  VERIFY(child.waitForFinished(10000) && child.exitCode()==42);
  VERIFY(readFile(file)==original);
  Canvas restored;
  VERIFY(restored.restore(readFile(file)));
  puts("Interrupted save preserved the original project");
  bg.setText("Comment","hidden-metadata");
  bg.setPixelColor(60,60,Qt::red);
  Mark secret{Text,{45,45},{90,90},Qt::blue,4};
  secret.text="private-layer";secret.visible=false;
  Mark cover{Cover,{40,40},{100,100},Qt::black,4};
  restored.load({bg,{secret,cover}});
  restored.colors(12,0,0);
  restored.undo();
  auto before=restored.project();
  auto flat=restored.flattenedProject();
  Canvas shared;
  VERIFY(!flat.isEmpty() && shared.restore(flat));
  VERIFY(shared.doc().marks.isEmpty() && shared.doc().image.textKeys().isEmpty());
  VERIFY(shared.doc().image.pixelColor(60,60)==QColor(Qt::black));
  VERIFY(!shared.canUndo() && !shared.canRedo() && !flat.contains("private-layer"));
  VERIFY(restored.project()==before && restored.canRedo());
  auto damaged=QJsonDocument::fromJson(before).object();
  auto png=QByteArray::fromBase64(damaged["png"].toString().toLatin1());
  png.chop(12);
  damaged["png"]=QString::fromLatin1(png.toBase64());
  VERIFY(!restored.restore(QJsonDocument(damaged).toJson()));
  damaged=QJsonDocument::fromJson(before).object();
  auto rows=damaged["marks"].toArray();auto row=rows[1].toArray();
  row[1]=QJsonValue::Null;rows[1]=row;damaged["marks"]=rows;
  VERIFY(!restored.restore(QJsonDocument(damaged).toJson()));
  VERIFY(!restored.restore(before.left(before.size()/2)));
  VERIFY(restored.project()==before && restored.canRedo());
  restored.undo(true);VERIFY(restored.doc().brightness==12);
  restored.undo();restored.colors(6,0,0);VERIFY(!restored.canRedo());
  puts("Flattening, corrupt projects and independent history OK");

  QDir dir(tmp.path());
  Recovery writer(tmp.path());
  auto save=[&](int n){
    page.first=n;page.revision=n;
    writer.snapshot(page);
    QElapsedTimer clock;clock.start();
    while(writer.writing() && clock.elapsed()<5000)QThread::msleep(5);
    return !writer.writing();
  };
  for(int n=1;n<=3;++n)VERIFY(save(n));
  const auto files=dir.entryList({"recovery-*.docap"},QDir::Files,QDir::Name);
  VERIFY(files.size()==3);
  auto oldest=dir.filePath(files.first());
  auto bytes=readFile(oldest);
  VERIFY(restored.restore(bytes) && restored.doc().first==1);
#ifdef Q_OS_WIN
  HANDLE reader=CreateFileW(reinterpret_cast<LPCWSTR>(oldest.utf16()),GENERIC_READ,
    FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
  VERIFY(reader!=INVALID_HANDLE_VALUE);
#else
  // POSIX allows replacing open files. Occupy the slot with a directory instead.
  VERIFY(QFile::rename(oldest,oldest+".bak") && QDir().mkdir(oldest));
#endif
  VERIFY(save(4));
#ifdef Q_OS_WIN
  CloseHandle(reader);
#else
  VERIFY(QDir().rmdir(oldest) && QFile::rename(oldest+".bak",oldest));
#endif
  VERIFY(readFile(oldest)==bytes);
  VERIFY(restored.restore(readFile(dir.filePath(files.at(1)))) && restored.doc().first==4);
  VERIFY(restored.restore(readFile(dir.filePath(files.at(2)))) && restored.doc().first==3);
  puts("Occupied oldest slot preserved, latest revision recovered from next slot");
  for(int n=5;n<=100;++n){page.first=n;page.revision=n;writer.snapshot(page);}
  QElapsedTimer clock;clock.start();
  while(writer.writing() && clock.elapsed()<5000)QThread::msleep(5);
  VERIFY(!writer.writing());
  bool latest=false;
  for(auto name:files){
    VERIFY(restored.restore(readFile(dir.filePath(name))));
    latest|=restored.doc().first==100;
  }
  VERIFY(latest && writer.clear());
  VERIFY(dir.entryList({"recovery-*.docap"},QDir::Files).isEmpty());
  puts("Latest revision retained after burst and copies removed on discard");
}
