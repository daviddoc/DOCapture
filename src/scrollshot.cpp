#include "scrollshot.h"
#include <algorithm>

namespace ScrollShot {
namespace {
// Samples from independent strips let one column change (scroll bar, caret).
constexpr int strips=5;
using Row=std::array<quint64,strips>;
QVector<Row> signatures(const QImage &im){
  QVector<Row> rows(im.height());
  const int margin=im.width()/40;
  const int width=im.width()-2*margin;
  const int n=qMin(64,width/strips);
  for(int y=0;y<im.height();++y){
    auto line=reinterpret_cast<const QRgb*>(im.constScanLine(y));
    for(int s=0;s<strips;++s){
      quint64 hash=1469598103934665603ULL;
      for(int k=0;k<n;++k){
        int x=margin+int(qint64(2*(s*n+k)+1)*width/(2*n*strips));
        hash=(hash^line[x])*1099511628211ULL;
      }
      rows[y][s]=hash;
    }
  }
  return rows;
}
bool alike(const Row &a,const Row &b){
  int equal=0;
  for(int s=0;s<strips;++s)equal+=a[s]==b[s];
  return equal>=4;
}
struct Match { int shift=0, seam=0; };
Match align(const QImage &prev,const QImage &next){
  const auto a=signatures(prev),b=signatures(next);
  const int h=prev.height(), minimum=qMax(24,h/5);
  QVector<int> votes(h);
  int changed=0;
  for(int y=0;y<h;++y)changed+=a[y]!=b[y];
  if(!changed)return {};
  // Only unique rows vote. Repeated blank lines and table grids give no evidence.
  for(int s=0;s<strips;++s){
    QHash<quint64,int> pos;
    for(int y=0;y<h;++y){
      auto key=a[y][s];
      if(pos.contains(key))pos[key]=-1;
      else pos.insert(key,y);
    }
    for(int y=0;y<h;++y){
      int d=pos.value(b[y][s],-1)-y;
      if(d>0 && d<=h-minimum)++votes[d];
    }
  }
  auto peak=std::max_element(votes.begin(),votes.end());
  int d=int(peak-votes.begin()),score=*peak;
  *peak=0;
  if(score<8 || 2*(*std::max_element(votes.begin(),votes.end()))>=score)return {-1,0};
  // Locate the moving overlap. Fixed headers and footers must be left outside it.
  int first=-1,end=0,matched=0,evidence=0;
  for(int y=0;y<h-d;++y){
    if(!alike(a[y+d],b[y]))continue;
    if(a[y+d]==a[y] && b[y+d]==b[y])continue;
    if(first<0)first=y;
    end=y+1;
    ++evidence;
  }
  if(first<0 || evidence<6)return {-1,0};
  int lo=first,hi=end;
  while(lo>0 && alike(a[lo-1+d],b[lo-1]))--lo;
  while(hi<h-d && alike(a[hi+d],b[hi]))++hi;
  for(int y=lo;y<hi;++y)matched+=alike(a[y+d],b[y]);
  if(hi-lo<minimum || matched*100<95*(hi-lo))return {-1,0};
  int seam=(first+end)/2;
  for(int i=0;i<hi-lo;++i){
    int y=seam+(i%2?-(i+1)/2:i/2);
    if(y>=lo && y<hi && alike(a[y+d],b[y]))return {d,y};
  }
  return {-1,0};
}
}
Result Series::append(const QImage &frame){
  int w=frame.width(),h=frame.height();
  if(w<80 || h<96 || (!last.isNull() && frame.size()!=last.size()))return Invalid;
  if(h>30000 || w>30000 || qint64(w)*h>32000000 || frames>=40)return Limit;
  auto current=frame.convertToFormat(QImage::Format_ARGB32);
  if(current.isNull())return Limit;
  current.setDevicePixelRatio(1);
  if(!frames){joined=last=current;++frames;return Added;}
  auto m=align(last,current);
  if(m.shift==0)return Duplicate;
  if(m.shift<0)return Uncertain;
  int height=joined.height()+m.shift;
  if(height>30000 || qint64(w)*height>32000000)return Limit;
  QImage output(w,height,QImage::Format_ARGB32);
  if(output.isNull())return Limit;
  // Copy pixels once at native resolution. Keep the first header and the newest footer.
  int split=height-h+m.seam;
  memcpy(output.bits(),joined.constBits(),qsizetype(split)*output.bytesPerLine());
  memcpy(output.scanLine(split),current.constScanLine(m.seam),qsizetype(h-m.seam)*output.bytesPerLine());
  joined=std::move(output);last=std::move(current);++frames;
  return Added;
}

Decision review(const Series &series,QString reason,bool resume){
  QDialog dlg;
  dlg.setWindowTitle("Captura con desplazamiento");
  auto layout=new QVBoxLayout(&dlg);
  auto &im=series.image();
  auto title=new QLabel(QString("%1 capturas   ·   %2 × %3 px").arg(series.count()).arg(im.width()).arg(im.height()));
  auto font=title->font();font.setBold(true);title->setFont(font);
  layout->addWidget(title);
  auto notice=new QLabel(reason);notice->setWordWrap(true);layout->addWidget(notice);
  auto view=new QScrollArea;
  view->setAlignment(Qt::AlignHCenter|Qt::AlignTop);
  auto picture=new QLabel;
  view->setWidget(picture);layout->addWidget(view,1);
  auto row=new QHBoxLayout;layout->addLayout(row);
  auto zoom=new QCheckBox("100 %");row->addWidget(zoom);row->addStretch();
  auto cancel=new QPushButton("Cancelar");row->addWidget(cancel);
  auto more=new QPushButton("Continuar");row->addWidget(more);more->setVisible(resume);
  auto edit=new QPushButton("Editar");edit->setObjectName("primary");edit->setDefault(true);row->addWidget(edit);
  auto render=[&]{
    int w=zoom->isChecked()?im.width():qMin(im.width(),qMax(1,view->viewport()->width()-24));
    picture->setPixmap(QPixmap::fromImage(im.scaledToWidth(w,Qt::SmoothTransformation)));
    picture->adjustSize();
  };
  QObject::connect(zoom,&QCheckBox::toggled,&dlg,render);
  QObject::connect(cancel,&QPushButton::clicked,&dlg,&QDialog::reject);
  QObject::connect(more,&QPushButton::clicked,&dlg,[&]{dlg.done(Continue);});
  QObject::connect(edit,&QPushButton::clicked,&dlg,[&]{dlg.done(Edit);});
  dlg.resize(QSize(820,760).boundedTo(QGuiApplication::primaryScreen()->availableSize()*0.9));
  QTimer::singleShot(0,&dlg,render);
  return Decision(dlg.exec());
}
}
