#include "theme.h"
#include "scrollshot.h"
#include "region.h"
using namespace ScrollShot;
#define REQUIRE(x) do { if(!(x)){qCritical()<<"Failed"<<__LINE__<<#x;return 1;} }while(false)

int main(int argc,char **argv){
  QApplication app(argc,argv);
  Theme::apply(0);
  QImage page(640,2400,QImage::Format_ARGB32);
  page.fill(Qt::white);
  QPainter p(&page);
  p.setFont(QFont("DejaVu Sans",14));
  for(int n=0;n<62;++n){
    p.setPen(QColor::fromHsv(n*37%360,180,118));
    p.drawText(28,n*38+24,QString("Actividad %1    ·    Materiales de formación    ·    %2").arg(n).arg(1729*n));
  }
  p.end();
  auto shot=[&](int pos,int length=540){
    QImage frame(640,length+90,QImage::Format_ARGB32);
    QPainter draw(&frame);
    draw.fillRect(frame.rect(),QColor("#172133"));
    draw.setPen(Qt::white);
    draw.drawText(20,33,"DOCapture");
    draw.drawImage(0,55,page,0,pos,640,length);
    draw.drawText(20,length+77,"Pie fijo");
    draw.end();
    return frame;
  };
  Series s;
  REQUIRE(s.append(shot(0))==Added);
  REQUIRE(s.append(shot(0))==Duplicate);
  for(int y:{127,376,525,777,1048}){
    REQUIRE(s.append(shot(y))==Added);
    REQUIRE(s.image()==shot(0,540+y));
  }
  REQUIRE(s.count()==6);
  REQUIRE(s.append(shot(33))==Uncertain);
  REQUIRE(s.append(shot(1800))==Uncertain);
  REQUIRE(s.append(shot(0,500))==Invalid);
  REQUIRE(s.image()==shot(0,1588));
  Series plain;
  REQUIRE(plain.append(page.copy(0,0,640,700))==Added);
  REQUIRE(plain.append(page.copy(0,300,640,700))==Added);
  REQUIRE(plain.image()==page.copy(0,0,640,1000));
  Series limits;
  for(int n=0;n<40;++n)REQUIRE(limits.append(page.copy(0,30*n,640,450))==Added);
  REQUIRE(limits.append(page.copy(0,1200,640,450))==Limit);
  REQUIRE(limits.image()==page.copy(0,0,640,1620));
  Series pattern;
  QImage grid(400,400,QImage::Format_ARGB32);
  for(int y=0;y<400;y++)std::fill_n(reinterpret_cast<QRgb*>(grid.scanLine(y)),400,y%10?0xffffffff:0xff000000);
  REQUIRE(pattern.append(grid.copy(0,0,400,300))==Added);
  REQUIRE(pattern.append(grid.copy(0,55,400,300))==Uncertain);
  REQUIRE(Series().append(grid.copy(0,0,50,100))==Invalid);
  REQUIRE(Series().append(QImage(80,30001,QImage::Format_RGB32))==Limit);
  Region picker(shot(0),{},false,true);
  REQUIRE(picker.findChildren<QPushButton*>().size()==2);
  QTimer::singleShot(100,&app,[&]{
    auto dlg=qobject_cast<QDialog*>(app.activeModalWidget());
    if(!dlg)return;
    if(app.arguments().contains("--preview"))dlg->grab().save("scrollshot.png");
    dlg->findChild<QCheckBox*>()->click();
    dlg->findChild<QPushButton*>("primary")->click();
  });
  REQUIRE(review(s,"Revisa la unión antes de editar.",true)==Edit);
  qInfo()<<"Scroll capture passed";
}
