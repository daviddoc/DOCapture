#pragma once
#include <QtWidgets>
using ActionBar=QHBoxLayout;
namespace Header {
enum Glyph {Menu,Folder,Paste,Copy,Export,Scan,Chevron,Text,Search};
inline bool light(){return qApp->property("lightTheme").toBool();}
inline QIcon icon(int id){
  QPixmap pix(48,40);pix.fill(Qt::transparent);
  QPainter p(&pix);p.setRenderHint(QPainter::Antialiasing);p.scale(1.6667,1.6667);
  const bool accent=id==Scan || id==Chevron;
  p.setPen(QPen(QColor(accent?(light()?"#ffffff":"#081c35"):(light()?"#244568":"#c3d5eb")),1.8,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
  auto line=[&](int a,int b,int c,int d){p.drawLine(a,b,c,d);};
  switch(id){
    case Menu:for(int y:{5,12,19})line(3,y,21,y);break;
    case Folder:p.drawPolygon(QPolygon{{2,5},{9,5},{12,8},{22,8},{22,20},{2,20}});line(2,11,22,11);break;
    case Paste:p.drawPolyline(QPolygon{{8,5},{4,5},{4,21},{20,21},{20,5},{16,5}});
      p.drawRoundedRect(8,2,8,6,2,2);line(8,12,16,12);line(8,16,13,16);break;
    case Copy:p.drawRoundedRect(8,8,13,13,2,2);p.drawPolyline(QPolygon{{5,16},{3,16},{3,3},{16,3},{16,5}});break;
    case Export:p.drawPolyline(QPolygon{{3,14},{3,20},{21,20},{21,14}});line(12,3,12,15);p.drawPolyline(QPolygon{{7,10},{12,15},{17,10}});break;
    case Chevron:p.translate(2,0);p.drawPolyline(QPolygon{{6,9},{12,15},{18,9}});break;
    case Search:p.drawEllipse(QPoint(10,10),7,7);line(15,15,21,21);break;
    default:
      for(int k=0;k<4;++k){p.drawPolyline(QPolygon{{3,8},{3,3},{8,3}});p.translate(24,0);p.rotate(90);}
      if(id==Text){line(8,8,16,8);line(12,8,12,16);}
      else p.drawEllipse(QPoint(12,12),4,4);
  }
  p.end();return QIcon(pix);
}
inline QPushButton *decorate(QPushButton *b,int id,bool collapse=false){
  b->setProperty("glyph",id);b->setIcon(icon(id));b->setIconSize({24,20});
  if(collapse)b->setProperty("caption",b->text());
  return b;
}
class Finder final:public QPushButton{
public:
  Finder(){
    setObjectName("finder");setAccessibleName("Buscar comando");setToolTip("Buscar comando · Ctrl+K");
    setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);setMaximumWidth(420);
  }
  QSize sizeHint()const override{return {42,qMax(34,fontMetrics().height()+12)};}
  void paintEvent(QPaintEvent *)override{
    QStyleOptionButton opt;initStyleOption(&opt);QStylePainter p(this);
    p.drawControl(QStyle::CE_PushButton,opt);
    auto fm=fontMetrics();
    QString label="Buscar comando",key="Ctrl+K";
    int tag=fm.horizontalAdvance(key)+14;
    bool full=width()>fm.horizontalAdvance(label)+tag+68;
    bool mini=width()<fm.horizontalAdvance(label)+50;
    Header::icon(Search).paint(&p,QRect(mini?(width()-20)/2:10,(height()-20)/2,24,20));
    if(mini)return;
    p.setPen(QColor(light()?"#445d79":"#a8bcd5"));
    p.drawText(rect().adjusted(38,0,0,0),Qt::AlignVCenter|Qt::AlignLeft,label);
    if(full){
      QRect tagBox(width()-tag-9,6,tag,height()-12);
      p.setPen(QColor(light()?"#bac9db":"#3a485e"));p.drawRoundedRect(tagBox,4,4);
      p.setPen(QColor(light()?"#445d79":"#a8bcd5"));p.drawText(tagBox,Qt::AlignCenter,key);
    }
  }
};
class Choice final:public QAbstractButton {
  int mode;
public:
  QSize sizeHint()const override{return {qMax(186,fontMetrics().horizontalAdvance(text())+48),qMax(142,100+2*fontMetrics().height())};}
  QSize minimumSizeHint()const override{return sizeHint();}
  Choice(int k,QString name):mode(k){
    setText(name);setFocusPolicy(Qt::StrongFocus);
    setAccessibleName(name);setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);
  }
  void keyPressEvent(QKeyEvent *e)override{
    if(e->key()==Qt::Key_Return || e->key()==Qt::Key_Enter){click();return;}
    QAbstractButton::keyPressEvent(e);
  }
  void enterEvent(QEnterEvent *e)override{QAbstractButton::enterEvent(e);update();}
  void leaveEvent(QEvent *e)override{QAbstractButton::leaveEvent(e);update();
  }
  void paintEvent(QPaintEvent*)override{
    QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
    bool hot=underMouse()||hasFocus(), day=light();
    QColor blue(day?"#1562ce":"#73b4ff"),edge(day?"#bdccde":"#344153");
    p.setPen(QPen(hot?blue:edge,hot?2:1));
    p.setBrush(QColor(day?(hot?"#e9f2ff":"#ffffff"):(hot?"#20344e":"#192230")));
    p.drawRoundedRect(rect().adjusted(1,1,-1,-1),13,13);
    p.save();p.translate(width()/2,isDown()?57:55);
    p.setPen(QPen(QColor(day?"#839dbc":"#59728f"),1.5));
    p.setBrush(QColor(day?"#e4edf9":"#233247"));
    p.drawRoundedRect(-39,-24,78,48,5,5);
    p.setPen(QPen(blue,2,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
    QColor wash=blue;wash.setAlpha(45);p.setBrush(wash);
    if(mode==0){
      p.drawRect(-23,-14,46,28);
      p.setBrush(blue);p.setPen(Qt::NoPen);
      for(int x:{-23,23})for(int y:{-14,14})p.drawRoundedRect(x-3,y-3,6,6,1,1);
    }else if(mode==1){
      p.drawRoundedRect(-21,-13,52,34,4,4);p.drawLine(-21,-4,31,-4);
      for(int x:{-15,-10,-5})p.drawPoint(x,-8);
    }else{
      p.drawRoundedRect(-39,-24,78,48,5,5);p.drawLine(0,24,0,31);p.drawLine(-13,31,13,31);
    }
    p.restore();p.setPen(QColor(day?"#153357":"#e7eef9"));
    auto f=font();f.setWeight(QFont::DemiBold);p.setFont(f);
    const int h=fontMetrics().height();
    p.drawText(QRect(0,86,width(),h+4),Qt::AlignCenter,text());
    p.setFont(font());
    p.setPen(QColor(day?"#405978":"#b3c5dc"));
    const QString detail=mode==0?"Marca una zona":mode==1?"Elige una ventana":"Todas las pantallas";
    p.drawText(QRect(4,91+h,width()-8,h+2),Qt::AlignCenter,
               fontMetrics().elidedText(detail,Qt::ElideRight,width()-8));
  }
};
}
