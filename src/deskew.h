#pragma once
#include <QtGui>
#include <cmath>

namespace OcrLens {
// Search for the angle that concentrates horizontal edges on the fewest rows.
// Work on a bounded thumbnail. Keep the original when evidence is weak.
inline double correction(const QImage &input){
  if(input.width()<100 || input.height()<40)return 0;
  auto im=input.size().boundedTo({1100,1100})==input.size()?input:
      input.scaled(1100,1100,Qt::KeepAspectRatio,Qt::SmoothTransformation);
  im=im.convertToFormat(QImage::Format_Grayscale8);
  QVector<QPoint> points;
  int w=im.width(),h=im.height();
  for(int y=3;y<h-3;y++){
    auto a=im.constScanLine(y-1),b=im.constScanLine(y+1);
    for(int x=3;x<w-3;x++)if(std::abs(int(a[x])-int(b[x]))>62)points.append({x,y});
  }
  if(points.size()<200 || points.size()>w*h*.35)return 0;
  auto score=[&](double angle){
    double slope=std::tan(qDegreesToRadians(angle));
    QVector<int> hist(h+320);
    for(auto pt:points)++hist[pt.y()+160+qRound((pt.x()-w/2)*slope)];
    double sum=0;
    for(double n:hist)sum+=n*n;
    return sum;
  };
  double base=score(0),best=base,angle=0;
  auto check=[&](double x){
    double s=score(x);
    if(s>best){best=s;angle=x;}
  };
  for(int i=-16;i<=16;++i)check(i*.5);
  double coarse=angle;
  for(int i=-4;i<=4;++i)if(std::abs(coarse+.1*i)<=8)check(coarse+.1*i);
  if(best<base*1.12 || std::abs(angle)<.25 || std::abs(angle)>=8)return 0;
  return angle;
}
inline QImage straighten(const QImage &im,double angle){
  if(!angle)return im;
  auto transform=QTransform().rotate(angle);
  auto bounds=transform.mapRect(QRectF(im.rect())).toAlignedRect();
  if(qint64(bounds.width())*bounds.height()>64000000)return {};
  QImage result(bounds.size(),QImage::Format_RGB32);
  if(result.isNull())return {};
  result.fill(Qt::white);
  QPainter p(&result);
  p.setRenderHint(QPainter::SmoothPixmapTransform);
  p.translate(-bounds.topLeft());
  p.rotate(angle);
  p.drawImage(0,0,im);p.end();
  return result;
}
}
