#include "teaching.h"
#include "profiles.h"
#define CHECK(x) do{if(!(x)){qCritical()<<__LINE__<<#x;return 1;}}while(false)
int main(int argc,char **argv){
  QApplication app(argc,argv);
  QJsonArray keys;
  for(QChar c:QString("JCFRENTPOHBDXAL"))keys.append(QString(c));
  QJsonObject old{{"keys",keys}};
  Profiles::extendKeys(old,"VCFRENTPOHBDXALJU");
  keys=old["keys"].toArray();
  CHECK(keys.size()==17 && keys[15].toString().isEmpty() && keys[16].toString()=="U");
  QImage bg(1000,760,QImage::Format_ARGB32);
  bg.fill(QColor("#182230"));
  QPainter p(&bg);
  p.setFont(QFont("DejaVu Sans",12));p.setPen(Qt::white);
  Page page{bg};
  QColor accent("#60b3ff");
  for(int i=0;i<Teaching::symbols.size();i++){
    QPointF a(100+i%5*200,60+i/5*150);
    QPointF radius=i==9?QPointF(84,22):QPointF(42,42);
    page.marks.append({TutorialMark,a-radius,a+radius,accent,4,"Ctrl + Mayús + S",{},i});
    p.drawText(QRectF(a.x()-98,a.y()+45,196,30),Qt::AlignCenter,Teaching::symbols[i]);
  }
  for(int i=0;i<Teaching::strokes.size();i++){
    QPointF a(46+i%4*245,320+i/4*110);
    auto type=i<3?i+(i+1)*16+(4-i)*80:i;
    auto b=a+(i>=9?QPointF(30,58):QPointF(156,30));
    if(i>=9){a.rx()+=63;b.rx()+=63;}
    page.marks.append({StrokeMark,a,b,accent,4,{},{},type});
    p.drawText(QRectF(3+i%4*245,380+i/4*110,240,26),Qt::AlignCenter,Teaching::strokes[i]);
  }
  p.end();page.image=bg;
  Canvas c,copy;
  c.load(page);
  auto im=c.renderImage();
  CHECK(im!=bg);
  if(app.arguments().contains("--preview"))im.save("teaching.png");
  auto data=c.project();
  if(app.arguments().contains("--preview")){
    QFile file("teaching.docap");
    CHECK(file.open(QIODevice::WriteOnly) && file.write(data)==data.size());
  }
  CHECK(QJsonDocument::fromJson(data).object()["version"].toInt()==7);
  CHECK(copy.restore(data));
  CHECK(copy.renderImage()==im);
  for(int i=0;i<page.marks.size();++i){
    auto &m=page.marks.at(i);
    CHECK(copy.doc().marks.at(i).variant==m.variant);
    CHECK(copy.doc().marks.at(i).type==m.type);
    Mark style{};style.type=m.type;style.readStyle(m.styleData());
    CHECK(style.variant==m.variant);
  }
  c.select(9);c.changeKeys("Alt + F4");
  CHECK(c.doc().marks.at(9).text=="Alt + F4");
  c.undo();CHECK(c.doc().marks.at(9).text=="Ctrl + Mayús + S");
  Mark pic{Picture,{10,10},{50,50},Qt::blue,2};pic.asset=bg.copy(0,0,40,40);
  c.load({bg,{pic,pic}});
  CHECK(copy.restore(c.project()) && copy.doc().marks.first().type==Picture);
  page.marks<<pic<<pic;
  c.load(page);CHECK(copy.restore(c.project()) && copy.doc().marks.last().asset==pic.asset);
  qInfo()<<"Teaching annotations OK";
}
