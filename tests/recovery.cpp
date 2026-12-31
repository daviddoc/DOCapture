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
