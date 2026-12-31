#define main docapture_entry
#include "main.cpp"
#undef main
#include "lenstable.h"
#include <QtTest>
#define CHECK(x) if(!(x)){qWarning()<<"FAIL"<<#x;return 1;}
int main(int argc,char **argv){
  QApplication app(argc,argv);
  if(app.platformName()!="offscreen")return 2;
  app.setQuitOnLastWindowClosed(false);
  // Use a real child process so no destructor can finish the interrupted write.
  if(app.arguments().contains("--interrupt-writer")){
    const auto dir=app.arguments().last();
    Recovery writer(dir);
    Page first{QImage(640,480,QImage::Format_RGB32),{}};
    first.image.fill(Qt::white);first.first=17;first.revision=1;
    writer.snapshot(first);
    for(int i=0;i<500 && QDir(dir).entryList({"*.docap"},QDir::Files).isEmpty();++i)
      QTest::qWait(10);
    if(QDir(dir).entryList({"*.docap"},QDir::Files).isEmpty())return 4;
    Page next{QImage(3840,2160,QImage::Format_RGB32),{}};
    next.image.fill(Qt::blue);next.first=18;next.revision=2;
    writer.snapshot(next);
    QFile ready(dir+"/ready");
    if(!ready.open(QIODevice::WriteOnly))return 5;
    ready.close();
    QTest::qWait(12000);
    return 6;
  }
  QTemporaryDir tmp;
  if(!tmp.isValid())return 3;
  qputenv("XDG_CONFIG_HOME",tmp.path().toUtf8());
  {
    auto dir=tmp.filePath("crash");
    CHECK(QDir().mkpath(dir));
    QProcess child;
    child.start(app.applicationFilePath(),{"-platform","offscreen","--interrupt-writer",dir});
    CHECK(child.waitForStarted(5000));
    for(int i=0;i<800 && !QFileInfo::exists(dir+"/ready");++i)QTest::qWait(10);
    bool ready=QFileInfo::exists(dir+"/ready");
    child.kill();CHECK(child.waitForFinished(5000) && ready);
    Recovery restarted(dir);bool found=false;
    for(const auto &path:restarted.available()){
      QFile file(path);Canvas restored;
      CHECK(file.open(QIODevice::ReadOnly) && restored.restore(file.readAll()));
      found |= restored.doc().first==17 && restored.doc().image.size()==QSize(640,480);
    }
    CHECK(found);
    qInfo()<<"OK abrupt shutdown: committed revision readable, no partial projects";
  }
  prepareEditor();
  Page page{QImage(1600,1200,QImage::Format_RGB32),{}};
  page.image.fill(Qt::white);page.revision=1;
  {Recovery r(tmp.path()); r.snapshot(page);
   page.revision=2;page.first=2;page.marks.append(Mark{Cover,{20,20},{100,100},Qt::black,4});
   r.snapshot(page);
   page.first=3;page.revision=3;
   r.snapshot(page);
  } // No Qt event processing before shutdown.
  Recovery restart(tmp.path());
  auto paths=restart.available();
  CHECK(!paths.isEmpty());
  QFile f(paths.first());CHECK(f.open(QIODevice::ReadOnly));
  Canvas restored;CHECK(restored.restore(f.readAll()));
  CHECK(restored.doc().first==3 && restored.doc().marks.size()==1);
  {
    Recovery discarded(tmp.filePath("discard"));
    discarded.snapshot(page);
    ++page.revision;discarded.snapshot(page);
    CHECK(discarded.clear());
  }
  CHECK(Recovery(tmp.filePath("discard")).available().isEmpty());
  qInfo()<<"OK recovery: latest on shutdown and clear";
  QList<OcrLens::Word> words{{QRect(0,0,50,20),"Curso","p","l",95},{QRect(200,0,50,20),"Horas","p","l",95}};
  OcrLens::Rows rows{{0,1}}; QWidget owner;
  int step=0;
  QTimer tableWatch;
  QObject::connect(&tableWatch,&QTimer::timeout,[&]{
    auto d=qobject_cast<QDialog*>(app.activeModalWidget());if(!d)return;
    if(auto msg=qobject_cast<QMessageBox*>(d)){
      auto b=msg->button(step==5?QMessageBox::Discard:QMessageBox::Cancel);
      if(b){++step;b->click();}
      return;
    }
    auto table=d->findChild<QTableWidget*>();if(!table)return;
    auto cell=table->item(0,0);
    if(step==0){
      cell->setText("CORREGIDO");++step;
      for(auto b:d->findChildren<QPushButton*>())if(b->text()=="Cerrar"){QTimer::singleShot(0,b,&QPushButton::click);break;}
    }else if(step==2 && cell->text()=="CORREGIDO"){
      ++step;QTimer::singleShot(0,d,[d]{QTest::keyClick(d,Qt::Key_Escape);});
    }else if(step==4 && cell->text()=="CORREGIDO"){
      ++step;QTimer::singleShot(0,d,&QDialog::close);
    }
  });
  tableWatch.start(40);OcrLens::editTable(&owner,words,rows);tableWatch.stop();
  CHECK(step==6);
  qInfo()<<"OK Lens: button, Escape, window close, cancel and discard";
  Editor e(true);e.show();QTest::qWait(120);
  auto c=e.findChild<Canvas*>(); QImage a(500,350,QImage::Format_RGB32);a.fill(Qt::red);
  c->load({a,{}});c->numbering(4,false);
  e.series.emplace();QImage bg(500,700,QImage::Format_RGB32);QRandomGenerator rng(91);
  for(int y=0;y<700;++y)for(int x=0;x<500;++x)bg.setPixel(x,y,0xff000000u|rng.generate());
  e.series->append(bg.copy(0,0,500,350));e.series->append(bg.copy(0,150,500,350));
  CHECK(e.series->count()==2);
  auto joined=e.series->image();
  int previews=0,questions=0;
  bool preserved=false;
  QTimer watch;QObject::connect(&watch,&QTimer::timeout,[&]{
    auto d=app.activeModalWidget();if(!d)return;
    if(auto msg=qobject_cast<QMessageBox*>(d)){
      auto b=msg->button(questions?QMessageBox::Discard:QMessageBox::Cancel);
      if(b){++questions;b->click();}
    }else if(d->windowTitle().contains("desplazamiento")){
      if(++previews==2)preserved=e.series && e.series->image()==joined && c->doc().image==a;
      d->findChild<QPushButton*>("primary")->click();
    }
  });
  watch.start(60);e.reviewSeries("Prueba",true);watch.stop();
  CHECK(previews==2 && questions==2 && preserved);
  CHECK(!e.series && c->doc().image==joined);
  qInfo()<<"OK scrolling: cancel, preserve both images, retry";
}
