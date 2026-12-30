#pragma once
#include <algorithm>
#include <QImage>
#include <QList>

// Find long, contrasting seams on both axes. Short strokes in labels are
// discarded by checking the whole perimeter of the proposed control.
inline QList<QRect> controlsAt(const QImage &im, QPoint p) {
  if (!im.rect().contains(p)) return {};
  auto edge=[&](bool vertical,int a,int b){
    auto pixel=[&](int i){return vertical?im.pixel(i,b):im.pixel(b,i);};
    auto x=pixel(a-1),y=pixel(a);
    return qMax(qAbs(qRed(x)-qRed(y)),qMax(qAbs(qGreen(x)-qGreen(y)),qAbs(qBlue(x)-qBlue(y))))>=16;
  };
  auto scan=[&](bool vertical,int sign){
    int a=vertical?p.x():p.y(), b=vertical?p.y():p.x();
    int limit=vertical?im.width():im.height(), cross=vertical?im.height():im.width();
    QList<int> hits;
    for(int i=a+(sign>0);i>0 && i<limit && hits.size()<7;i+=sign){
      int count=0;
      for(int j=-8;j<=8;j+=2)
        if(b+j>=0 && b+j<cross && edge(vertical,i,b+j)) ++count;
      if(count>=5 && (hits.isEmpty() || qAbs(i-hits.last())>2)) hits<<i;
    }
    return hits;
  };
  auto left=scan(true,-1),right=scan(true,1),top=scan(false,-1),bottom=scan(false,1);
  auto seam=[&](bool v,int a,int from,int to){
    int count=0;
    for(int i=1;i<=13;i++) count+=edge(v,a,from+(to-from)*i/14);
    return count>=9;
  };
  QList<QRect> result;
  for(int l:left) for(int r:right) for(int t:top) for(int b:bottom)
    if(r-l>=12 && b-t>=12 && seam(true,l,t,b) && seam(true,r,t,b)
        && seam(false,t,l,r) && seam(false,b,l,r)) result<<QRect(l,t,r-l,b-t);
  std::sort(result.begin(),result.end(),[](QRect a,QRect b){
    return qint64(a.width())*a.height()<qint64(b.width())*b.height();
  });
  return result;
}
