#include "canvas.h"
#include "recovery.h"
#include "projectpath.h"
#include <cstdio>
#define CHECK(x) do{if(!(x)){qCritical()<<"Failed at"<<__LINE__<<#x;return 1;}}while(false)
static bool writeFile(QString name,const QByteArray &b){
  QFile f(name);return !b.isEmpty()&&f.open(QIODevice::NewOnly|QIODevice::WriteOnly)&&f.write(b)==b.size();
}
int main(int argc,char**argv){
  QApplication app(argc,argv);
  app.setFont(QFont("DejaVu Sans"));
  Canvas c,d;
  if(argc==3){
    QFile file(argv[1]);CHECK(file.open(QIODevice::ReadOnly));
    CHECK(c.restore(file.readAll()));
    CHECK(writeFile(argv[2],c.project()));
    for(auto &m:c.doc().marks)qInfo()<<m.type<<m.a<<m.color.name();
    return 0;
  }
  QTemporaryDir run;
  if(!qEnvironmentVariableIsSet("DOCAPTURE_SVG_EXAMPLES")){
    CHECK(run.isValid() && QDir::setCurrent(run.path()));
  }
  CHECK(ProjectPath::output("ejemplo")=="ejemplo.svg");
  CHECK(ProjectPath::output("ejemplo.SVG")=="ejemplo.SVG");
  Page p;p.image=QImage(960,510,QImage::Format_RGB32);p.image.fill(Qt::white);
  {QPainter a(&p.image);a.fillRect(0,0,960,110,QColor("#153353"));
   QFont font("DejaVu Sans");font.setPixelSize(30);font.setBold(true);a.setFont(font);a.setPen(Qt::white);
   a.drawText(50,66,"Aula digital    /    Recursos");
   a.setPen(QColor("#143453"));a.drawText(68,238,"Guía de actividades");
   a.setPen(Qt::NoPen);a.setBrush(QColor("#144ba0"));a.drawRoundedRect(640,184,220,82,12,12);
   a.setPen(Qt::white);a.drawText(657,235,"Descargar");}
  auto add=[&](int t,QPointF a,QPointF b,int width=5,QString color="#de451a")->Mark&{
    p.marks.append(Mark{t,a,b,QColor(color),width});return p.marks.last();};
  add(Box,{628,172},{872,278},4).variant=1;
  add(Arrow,{560,350},{670,288});
  add(Step,{145,360},{145,360},7);
  add(Text,{200,370},{200,370},5,"#143453").text="Descarga la guía";
  c.load(p);auto simple=c.project();
  CHECK(simple.contains("<svg") && !simple.contains("docap:scene") && simple.count("data:image/png")==1);
  CHECK(d.restore(simple)&&d.doc().marks.size()==4);
  CHECK(writeFile("Tutorial.svg",simple));
  CHECK(!d.restore("{\"version\":7}"));CHECK(d.doc().marks.size()==4);
  // Check metadata removal in both the borrowed and converted pixel paths.
  for(auto format:{QImage::Format_RGB32,QImage::Format_ARGB32_Premultiplied,QImage::Format_RGB888}){
    auto sample=p.image.convertToFormat(format);
    sample.setText("Comment","not-for-export");
    auto data=Canvas::encode(Page{sample,{}});
    CHECK(!data.isEmpty() && d.restore(data));
    CHECK(d.doc().image.textKeys().isEmpty());
    CHECK(d.doc().image.convertToFormat(QImage::Format_RGB32)==p.image);
    CHECK(sample.text("Comment")=="not-for-export");
  }
  auto original=p;
  for(int t=Arrow;t<=Picture;t++){
    p=original;
    auto &m=add(t,{75,180},{370,262});
    if(t==Picture){m.asset=QImage(70,50,QImage::Format_RGB32);m.asset.fill(Qt::green);}
    if(t==Text || t==Bubble)m.text="Texto & prueba";
    if(t==Pen)m.points=QPolygonF{{45,60},{52,78},{96,162}};
    c.load(p);
    auto b=c.project();
    CHECK(d.restore(b));CHECK(d.doc().marks.size()==5);
    CHECK(d.doc().marks.last().type==t);
    CHECK(c.renderImage()==d.renderImage());
    qInfo()<<"tool"<<t<<"OK"<<b.size();
  }
  p=original;
  p.margin=14;p.brightness=11;p.contrast=-10;p.saturation=5;
  p.marks[0].shadow.enabled=true;
  p.marks[1].visible=false;p.marks[3].locked=true;
  p.marks[3].rich=QJsonArray{QJsonArray{0,8,"DejaVu Sans",23,true,false,true,1}};
  add(Lens,{360,224},{440,286},10);
  auto &pic=add(Picture,{770,364},{840,434});
  pic.asset=QImage(20,20,QImage::Format_RGB32);pic.asset.fill(QColor("#3376cd"));
  Mark second=pic;second.shift({-80,0});p.marks<<second;
  add(Cover,{46,180},{250,264});
  c.load(p);
  auto b=c.project();CHECK(!b.isEmpty()&&b.count("data:image/png")==3);
  CHECK(writeFile("Avanzado.svg",b));CHECK(d.restore(b));
  CHECK(c.renderImage()==d.renderImage());
  CHECK(!d.doc().marks[1].visible&&d.doc().marks[3].locked&&d.doc().marks[3].rich==p.marks[3].rich);
  CHECK(d.doc().marks[5].asset.cacheKey()==d.doc().marks[6].asset.cacheKey());
  CHECK(c.renderImage().save("ref.png"));
  auto corrupt=b;corrupt.replace("id=\"preview\"","id=\"preview\" transform=\"translate(90)\"");
  auto revision=d.doc().revision;CHECK(!d.restore(corrupt)&&d.doc().revision==revision);
  CHECK(!d.restore(b.left(b.size()/2)));
  CHECK(!d.restore(QByteArray("<!DOCTYPE svg>")+b));
  auto flat=c.flattenedProject();CHECK(flat.count("data:image/png")==1&&!flat.contains("docap:scene"));
  CHECK(d.restore(flat)&&d.doc().marks.isEmpty()&&d.doc().image.pixelColor(130,234)==Qt::black);
  QTemporaryDir tmp;CHECK(tmp.isValid());
  {
    Recovery r(tmp.path());
    for(int i=1;i<=9;i++){p.revision=i;p.first=i;r.snapshot(p);}
  }
  Recovery reader(tmp.path());bool latest=false;
  for(auto name:reader.available()){
    QFile f(name);CHECK(name.endsWith(".svg")&&f.open(QIODevice::ReadOnly));
    CHECK(d.restore(f.readAll()));
    latest|=d.doc().first==9;
  }
  CHECK(latest);
  {Recovery r(tmp.path());p.revision++;r.snapshot(p);CHECK(r.clear());}
  CHECK(reader.available().size()<=3);
  qInfo()<<"Native SVG, effects, redaction, invalid data, recovery OK";
  return 0;
}
