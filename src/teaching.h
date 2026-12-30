#pragma once
#include "canvas.h"

namespace Teaching {
inline const QStringList symbols={"Clic izquierdo","Clic derecho","Doble clic","Arrastrar","Rueda","Pulsación mantenida","Toque","Deslizar","Pellizcar","Teclas"};
inline const QStringList strokes={"Línea continua","Línea discontinua","Línea de puntos","Subrayado recto","Subrayado discontinuo","Subrayado ondulado","Tachado simple","Tachado doble","Tachado en cruz","Llave izquierda","Llave derecha","Corchete izquierdo","Corchete derecho"};
inline const QStringList ends={"Libre","Círculo","Cuadrado","Barra","Punta"};
inline void line(QPainter &p,const Mark &m){
  const int style=m.variant%16;
  const double w=m.width;
  QRectF r=m.bounds();
  if(style>=8){
    if(style==8){p.drawLine(r.topLeft(),r.bottomRight());p.drawLine(r.topRight(),r.bottomLeft());return;}
    if(style==10 || style==12){p.translate(2*r.center().x(),0);p.scale(-1,1);}
    if(style>10){p.drawPolyline(QPolygonF{r.topRight(),r.topLeft(),r.bottomLeft(),r.bottomRight()});return;}
    p.translate(r.topLeft());
    double x=r.width(),h=r.height();
    QPainterPath q({x,0});
    q.cubicTo(0,0,x,.48*h,0,.5*h);
    q.cubicTo(x,.52*h,0,h,x,h);
    p.drawPath(q);return;
  }
  QLineF axis(m.a,m.b);
  if(style>=3){
    double y=style<6?r.bottom():r.center().y();
    axis=QLineF(r.left(),y,r.right(),y);
  }
  double len=axis.length();
  if(len<.1)return;
  p.translate(axis.p1());p.rotate(-axis.angle());
  auto pen=p.pen();
  if(style==1 || style==4)pen.setStyle(Qt::DashLine);
  if(style==2)pen.setStyle(Qt::DotLine);
  p.setPen(pen);
  if(style==5){
    int n=qBound(1,qRound(len/(6*w)),1500);
    double dx=len/n;
    QPainterPath wave;
    for(int i=0;i<n;++i){
      wave.quadTo((i+.25)*dx,-2*w,(i+.5)*dx,0);
      wave.quadTo((i+.75)*dx,2*w,(i+1)*dx,0);
    }
    p.drawPath(wave);
  }else if(style==7){
    for(double y:{-w,w})p.drawLine(QPointF(0,y),QPointF(len,y));
  }else p.drawLine(QPointF(),QPointF(len,0));
  if(style>2)return;
  pen.setStyle(Qt::SolidLine);p.setPen(pen);p.setBrush(m.color);
  auto end=[&](int kind){
    if(kind==1)p.drawEllipse(QPointF(),w,w);
    if(kind==2)p.drawRect(QRectF(-w,-w,2*w,2*w));
    if(kind==3)p.drawLine(QPointF(0,-2*w),QPointF(0,2*w));
    if(kind==4)p.drawPolygon(QPolygonF{{0,0},{3*w,-1.5*w},{3*w,1.5*w}});
  };
  end(m.variant/16%5);p.translate(len,0);p.rotate(180);end(m.variant/80);
}

inline void symbol(QPainter &p,const Mark &m){
  QRectF r=m.bounds();
  if(r.isEmpty())return;
  auto dark=QColor("#101b2c"),light=QColor("#f8fafc");
  int v=m.variant;
  if(v==9){
    auto text=m.text.isEmpty()?QString("Ctrl + C"):m.text.left(64);
    auto font=p.font();font.setBold(true);font.setPixelSize(32);
    double k=qMin(r.height()/56.,r.width()/(QFontMetricsF(font).horizontalAdvance(text)+30));
    if(k<=0)return;
    p.translate(r.center());p.scale(k,k);p.setFont(font);
    QRectF box(-r.width()/k/2,-r.height()/k/2,r.width()/k,r.height()/k);
    p.setPen(QPen(m.color,qMin(6.,m.width*.65)));p.setBrush(dark);
    p.drawRoundedRect(box.adjusted(3,3,-3,-3),9,9);
    p.setPen(light);p.drawText(box,Qt::AlignCenter,text);return;
  }
  double k=qMin(r.width(),r.height())/100.;
  p.translate(r.center());p.scale(k,k);p.translate(-50,-50);
  auto pen=[&](QColor c,double width=4){p.setPen(QPen(c,width,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));};
  auto arrow=[&](int x,int y,int angle){
    p.save();p.translate(x,y);p.rotate(angle);
    p.drawPolyline(QPolygon{{-7,7},{0,0},{7,7}});p.restore();
  };
  if(v<6){
    p.translate(v>=2?-10:0,0);
    QRectF body(22,9,56,82);
    QPainterPath shell;shell.addRoundedRect(body,27,27);
    p.fillPath(shell,dark);
    p.save();p.setClipPath(shell);
    if(v!=4)p.fillRect(v==1?QRect(50,9,28,34):QRect(22,9,28,34),m.color);
    p.restore();pen(light);p.setBrush(Qt::NoBrush);p.drawPath(shell);
    p.drawLine(23,43,77,43);p.drawLine(50,10,50,43);
    pen(dark,3);p.setBrush(v==4?m.color:light);p.drawRoundedRect(44,20,12,19,6,6);
    pen(m.color,5);p.setBrush(Qt::NoBrush);
    if(v==2 || v==5){
      p.setBrush(dark);p.drawEllipse(QPoint(83,24),17,17);
      if(v==2){
        QFont f=p.font();f.setPixelSize(21);f.setBold(true);p.setFont(f);pen(light);
        p.drawText(QRect(65,6,36,36),Qt::AlignCenter,"2");
      }else p.drawPolyline(QPolygon{{83,14},{83,24},{91,28}});
    }
    if(v==3){p.drawLine(60,62,102,20);arrow(102,20,45);}
    if(v==4){p.drawLine(98,22,98,78);arrow(98,22,0);arrow(98,78,180);}
    return;
  }
  pen(m.color,5);p.setBrush(dark);
  if(v==8){
    p.drawEllipse(QPoint(15,50),11,11);p.drawEllipse(QPoint(85,50),11,11);
    p.drawLine(26,50,42,50);arrow(42,50,90);p.drawLine(74,50,58,50);arrow(58,50,-90);return;
  }
  if(v==6)p.drawEllipse(QPoint(40,26),21,21);
  else {p.drawLine(22,13,87,13);arrow(87,13,90);}
  QPainterPath hand({32,60});hand.lineTo(32,32);hand.cubicTo(32,21,48,21,48,32);
  hand.lineTo(48,49);hand.cubicTo(68,45,84,54,80,74);hand.lineTo(74,93);
  hand.lineTo(38,93);hand.lineTo(14,62);hand.cubicTo(11,54,20,48,32,60);
  pen(light,4);p.drawPath(hand);
}
}
