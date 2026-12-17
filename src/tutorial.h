#pragma once
#include <QtWidgets>
namespace Studio {
struct Tutorial {
  struct Mark { QColor color; QPolygonF points; };
  QList<Mark> strokes, boardStrokes;
  bool board=false, halo=false, clicks=false, zoom=false, down=false;
  int radius=32;
  QColor color{"#ffc233"};
  QPointF pointer{-1,-1}, pulse;
  QElapsedTimer flash, badge;
  QString caption;
  QList<Mark>& ink() { return board ? boardStrokes : strokes; }
  void point(QPointF pos, bool pressed) {
    pointer=pos;
    if (pressed && !down && pos.x()>=0 && pos.y()>=0 && clicks) {
      pulse=pos;
      flash.start();
    }
    down=pressed;
  }
  void paint(QImage &frame) {
    if (frame.isNull()) return;
    if (board) frame.fill(QColor("#162537"));
    const auto w=frame.width(), h=frame.height();
    auto pixel=[=](QPointF p){return QPointF(p.x()*w,p.y()*h);};
    auto center=pixel(pointer);
    double unit=qMax(.45, qMin(w/1280.,h/720.));
    bool visible=QRectF(0,0,1,1).contains(pointer);
    double lens=unit*86;
    QRect sample(0,0,qRound(lens),qRound(lens));
    sample.moveCenter(center.toPoint());
    QImage detail;
    if(visible && zoom && !board) detail=frame.copy(sample);
    QPainter p(&frame);
    p.setRenderHint(QPainter::Antialiasing);
    if(!detail.isNull()){
      QPainterPath circle;
      circle.addEllipse(center,lens,lens);
      p.save();
      p.setClipPath(circle);
      p.drawImage(circle.boundingRect(),detail);
      p.restore();
      p.setPen(QPen(Qt::white,unit*3));
      p.drawPath(circle);
    }
    for(const auto &stroke:ink()){
      if(stroke.points.isEmpty()) continue;
      p.setPen(QPen(stroke.color,4*unit,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
      if(stroke.points.size()==1) p.drawPoint(pixel(stroke.points.first()));
      else p.drawPolyline(QTransform::fromScale(w,h).map(stroke.points));
    }
    if(visible && halo){
      QColor tint=color;
      tint.setAlpha(70);
      p.setBrush(tint);
      p.setPen(QPen(color,2*unit));
      p.drawEllipse(center,unit*radius,unit*radius);
      p.setBrush(color);
      p.drawEllipse(center,3*unit,3*unit);
    }
    if(clicks && flash.isValid() && flash.elapsed()<550){
      double t=qMin(1.,flash.elapsed()/550.);
      p.setOpacity(1-t);
      p.setBrush(Qt::NoBrush);
      p.setPen(QPen(color,5*unit));
      double r=unit*(9+55*t);
      p.drawEllipse(pixel(pulse),r,r);
      p.setOpacity(1);
    }
    if(badge.isValid() && badge.elapsed()<2500 && !caption.isEmpty()){
      QFont font=p.font();
      font.setPixelSize(qRound(26*unit));
      font.setBold(true);
      p.setFont(font);
      auto text=p.fontMetrics().elidedText(caption,Qt::ElideRight,int(w*.8));
      double bw=p.fontMetrics().horizontalAdvance(text)+40*unit;
      QRectF box((w-bw)/2,h-84*unit,bw,54*unit);
      p.setBrush(QColor(13,20,30,230));
      p.setPen(Qt::NoPen);
      p.drawRoundedRect(box,10*unit,10*unit);
      p.setPen(Qt::white);
      p.drawText(box,Qt::AlignCenter,text);
    }
  }
};
bool primaryPressed();
}
