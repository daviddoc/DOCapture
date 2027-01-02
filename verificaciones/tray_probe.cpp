#include "resident.h"
#include "region.h"
#include <QtTest>
#include <random>
#define CHECK(x) if(!(x)){qWarning()<<"FAIL"<<#x;return 1;}
void metrics(QString name){
 QFile f("/proc/self/smaps_rollup");
 if(!f.open(QIODevice::ReadOnly))return;
 for(auto l:f.readAll().split('\n'))if(l.startsWith("Rss:")||l.startsWith("Pss:")||l.startsWith("Anonymous:"))name+=" "+l.simplified();
 qInfo().noquote()<<name;
}
int main(int argc,char **argv){
 QApplication app(argc,argv);
 if(app.platformName()!="offscreen")return 2;
 QTemporaryDir tmp;
 qputenv("XDG_CONFIG_HOME",tmp.path().toUtf8());
 app.setQuitOnLastWindowClosed(false);
 CHECK(launchCommand({"DOCapture"},false)=="tray");
 CHECK(launchCommand({"DOCapture"},true)=="show");
 CHECK(launchCommand({"DOCapture","--tray"},true)=="tray");
 CHECK(launchCommand({"DOCapture","--editor"},false)=="show");
 CHECK(launchCommand({"DOCapture","--region"},false)=="region");
 for(QString flag:{"scroll","menu","window","element","repeat","desktop","ocr","active-window"}){
   CHECK(launchCommand({"DOCapture","--"+flag},true)==flag.toLatin1());
 }
 Resident service(true);
 service.invoke(launchCommand({"DOCapture"},false));CHECK(!service.active() && !app.property("editorPrepared").toBool());metrics("cold tray");
 service.invoke("show");QTest::qWait(100);metrics("empty");
 QPointer<Editor> was=service.active();
 was->close();QTest::qWait(150);CHECK(!was&&!service.active());metrics("empty tray");
 QTimer::singleShot(60,[]{if(auto d=qApp->activeModalWidget())d->close();});
 service.invoke("scroll");
 CHECK(service.active());
 QTest::qWait(150);
 CHECK(!service.active());
 service.invoke("region");
 CHECK(service.active() && service.active()->isHidden());
 QImage sample(80,60,QImage::Format_RGB32);sample.fill(Qt::cyan);
 service.active()->deliver(Region::Copy,sample,{});
 CHECK(service.active()->isHidden());
 QTest::qWait(150);
 CHECK(!service.active() && app.clipboard()->image().size()==sample.size());
 service.invoke("region");
 auto capture=service.active()->findChild<Capture*>();
 CHECK(capture);
 capture->cancelled=true;capture->ready({},"Cancel");
 QTest::qWait(150);
 CHECK(!service.active());
 service.invoke("show");
 auto canvas=[&]{return service.active()->findChild<Canvas*>();};
 auto c=canvas(); CHECK(c);
 QImage bg(3840,2160,QImage::Format_RGB32);bg.fill(Qt::white);
 {QPainter p(&bg);for(int i=30;i<2160;i+=30)p.drawText(50,i,"DOCapture 4K");}
 auto hash=[](const QImage &i){return QCryptographicHash::hash(QByteArrayView((const char*)i.constBits(),i.sizeInBytes()),QCryptographicHash::Sha256);};
 auto before=hash(bg);
 c->load({bg,{{Box,{20,20},{90,90},Qt::green,3}}});bg={};
 c->select(0);c->duplicate();c->select(1);c->duplicate();c->undo();
 CHECK(c->canRedo() && c->canUndo()); QTest::qWait(150);
 service.active()->lastRect={20,20,40,40};
 metrics("4K");service.active()->close();
 for(int i=0;i<100 && !service.packed();i++)QTest::qWait(50);
 CHECK(!service.active() && service.packed());QTest::qWait(1200);metrics("4K tray");
 auto tray=service.icon();emit tray->activated(QSystemTrayIcon::Trigger);
 CHECK(service.active()->lastRect==QRect(20,20,40,40));
 c=canvas();CHECK(hash(c->doc().image)==before && c->canRedo() && c->canUndo());
 c->undo(true);CHECK(c->doc().marks.size()==3);c->undo();CHECK(c->doc().marks.size()==2);
 for(int i=0;i<10;i++){
   service.active()->close();QTest::qWait(8);CHECK(!service.active());
   service.invoke("show");CHECK(hash(canvas()->doc().image)==before);
 }
 service.active()->close();QTest::qWait(1500);metrics("10 cycles tray");
 {
   Canvas probe;
   Standby test;
   QImage first(1920,1080,QImage::Format_ARGB32_Premultiplied);
   first.fill(Qt::red);
   first.setColorSpace(QColorSpace::SRgb);
   first.setDotsPerMeterX(4000);
   auto second=first.copy();second.fill(Qt::blue);
   auto extra=first.copy();extra.fill(Qt::green);
   Mark picture{Picture,{0,0},{20,20},Qt::white,1};
   picture.asset=extra;
   probe.load({first,{picture}});
   probe.past.append(Page{second,{picture}});
   probe.future.append(Page{first,{picture}});
   auto h1=hash(first),h2=hash(second),h3=hash(extra);
   first={};second={};extra={};picture.asset={};
   metrics("3 rasters before");
   test.store(probe);
   for(int i=0;i<100 && test.rasterCount()!=3;++i)QTest::qWait(50);
   CHECK(test.rasterCount()==3);metrics("3 rasters parked");
   CHECK(test.restore(probe));
   CHECK(hash(probe.page.image)==h1 && hash(probe.past.at(0).image)==h2);
   CHECK(probe.page.image.dotsPerMeterX()==4000 && probe.page.image.colorSpace()==QColorSpace::SRgb);
   CHECK(probe.future.at(0).image.cacheKey()==probe.page.image.cacheKey());
   CHECK(hash(probe.page.marks.at(0).asset)==h3);
   CHECK(probe.past.at(0).marks.at(0).asset.cacheKey()==probe.page.marks.at(0).asset.cacheKey());
   for(int i=0;i<5;++i){
     test.store(probe);CHECK(test.restore(probe));
   }
   CHECK(hash(probe.page.image)==h1);
   // Delayed results from those sessions must never populate the next one.
   QImage replacement(800,600,QImage::Format_RGB32);replacement.fill(Qt::cyan);
   probe.load({replacement,{}});test.store(probe);
   for(int i=0;i<100 && !test.compressed();++i)QTest::qWait(50);
   CHECK(test.rasterCount()==1 && test.restore(probe));
   CHECK(probe.doc().image==replacement && !probe.canUndo() && !probe.canRedo());
 }
 {
   Canvas probe;
   Standby test;
   // Alternating transparent scanlines, followed by new and repeated rows.
   QImage stripes(1025,1024,QImage::Format_ARGB32);
   for(int y=0;y<stripes.height();++y){
     auto row=reinterpret_cast<QRgb*>(stripes.scanLine(y));
     for(int x=0;x<stripes.width();++x)row[x]=qRgba(x%256,y%2,y/256,(x+y%2)%256);
   }
   stripes.setOffset({13,-2});
   const auto pixels=hash(stripes);
   probe.load({stripes,{}});stripes={};
   test.store(probe);
   for(int i=0;i<200&&!test.compressed();++i)QTest::qWait(25);
   CHECK(test.compressed() && test.restore(probe));
   CHECK(hash(probe.page.image)==pixels && probe.page.image.offset()==QPoint(13,-2));
   // A high-entropy image must not stall the queue or displace its history.
   QImage noise(2048,1024,QImage::Format_RGB32);
   std::mt19937 rng(37);
   auto bits=reinterpret_cast<QRgb*>(noise.bits());
   for(int i=0;i<2048*1024;++i)bits[i]=0xff000000u|rng();
   const auto original=hash(noise);
   auto older=probe.page;
   probe.load({noise,{}});noise={};probe.past.append(older);
   test.store(probe);
   for(int i=0;i<200&&!test.compressed();++i)QTest::qWait(25);
   CHECK(test.rasterCount()==1 && test.restore(probe));
   CHECK(hash(probe.page.image)==original && hash(probe.past.last().image)==pixels);
   qInfo()<<"OK: transparent scanlines, noise, queue progress and history";
 }
 auto answer=[&](QMessageBox::StandardButton b){
    QTimer::singleShot(40,[b]{
      auto msg=qobject_cast<QMessageBox*>(qApp->activeModalWidget());
      if(!msg)std::exit(5);
      msg->button(b)->click();
    });
    tray->contextMenu()->actions().last()->trigger();
 };
 answer(QMessageBox::Cancel);
 CHECK(!service.active()->exiting && service.active()->isVisible() && canvas()->doc().marks.size()==2);
 answer(QMessageBox::Discard);CHECK(service.active()->exiting);
 qInfo()<<"OK: restore, lossless raster, undo, redo, region, early wake, cancel and exit";
}
