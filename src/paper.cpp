#include "paper.h"
#include "dialogs.h"
#include <algorithm>
#include <cmath>

namespace Paper {
// Corners are fractions of the original page, clockwise from the top left.
QPolygonF full(){return {{0,0},{1,0},{1,1},{0,1}};}
static double area(const QPolygonF &q){
  double twice=0;
  for(int i=0;i<4;i++){
    auto u=q[i],v=q[(i+1)%4];
    twice+=u.x()*v.y()-v.x()*u.y();
  }
  return twice*.5;
}
bool valid(const QPolygonF &q){
  if(q.size()!=4 || area(q)<.0005)return false;
  for(int i=0;i<4;i++){
    auto p=q[i],a=q[(i+1)%4]-p,b=q[(i+2)%4]-q[(i+1)%4];
    if(!qIsFinite(p.x()) || !qIsFinite(p.y()) || !QRectF(0,0,1,1).contains(p))return false;
    double length=std::hypot(a.x(),a.y());
    if(length<.01 || a.x()*b.y()-a.y()*b.x()<.08*length*std::hypot(b.x(),b.y()))return false;
  }
  return true;
}
static QImage small(const QImage &im,int side){
  return qMax(im.width(),im.height())<=side?im:
      im.scaled(side,side,Qt::KeepAspectRatio,Qt::SmoothTransformation);
}
// The Android scanner uses connected bright regions at several thresholds.
// Exclude the outer background and keep the largest plausible sheet.
QPolygonF detect(const QImage &im){
  auto g=small(im,680).convertToFormat(QImage::Format_Grayscale8);
  int w=g.width(),h=g.height(),n=w*h;
  if(w<32 || h<32)return {};
  QByteArray gray(n,0);
  int low=255,high=0;
  for(int y=0;y<h;++y)for(int x=0;x<w;++x){
    int v=g.constScanLine(y)[x];
    gray[y*w+x]=char(v);low=qMin(low,v);high=qMax(high,v);
  }
  if(high-low<28)return {};
  QVector<int> queue(n);
  QPolygonF best;
  double score=0;
  for(int step=1;step<=5;step++){
    int threshold=low+(high-low)*step/6;
    QByteArray seen(n,0);
    for(int start=0;start<n;start++){
      if(seen[start] || uchar(gray[start])<threshold)continue;
      int count=1,border=0;
      queue[0]=start;seen[start]=1;
      QPoint tl(start%w,start/w),tr=tl,bl=tl,br=tl;
      auto push=[&](int i){
        if(!seen[i] && uchar(gray[i])>=threshold){queue[count++]=i;seen[i]=1;}
      };
      for(int j=0;j<count;++j){
        int i=queue[j],x=i%w,y=i/w;
        if(!x || !y || x==w-1 || y==h-1)border++;
        if(x+y<tl.x()+tl.y())tl={x,y};
        if(x+y>br.x()+br.y())br={x,y};
        if(x-y>tr.x()-tr.y())tr={x,y};
        if(x-y<bl.x()-bl.y())bl={x,y};
        if(x)push(i-1);
        if(y)push(i-w);
        if(x+1<w)push(i+1);
        if(y+1<h)push(i+w);
      }
      if(count<n*.10 || border>(w+h)*.35)continue;
      QPolygonF q{{double(tl.x())/w,double(tl.y())/h},{(tr.x()+1.)/w,double(tr.y())/h},
                  {(br.x()+1.)/w,(br.y()+1.)/h},{double(bl.x())/w,(bl.y()+1.)/h}};
      double a=area(q)*n;
      if(a<n*.12 || count<a*.5 || count>a*1.12 || !valid(q))continue;
      double quality=qMin(a,double(count))*(1.-double(border)/(w+h));
      if(quality>score){best=q;score=quality;}
    }
  }
  // Exclude the antialiased boundary of the desk. A single dark line
  // may otherwise be interpreted as a column of bars by OCR.
  if(!best.empty()){
    auto inset=best;
    for(int i=0;i<4;i++){
      for(int j:{(i+1)%4,(i+3)%4}){
        auto delta=best[j]-best[i];
        double length=std::hypot(delta.x()*w,delta.y()*h);
        inset[i]+=delta*qMin(.015,1.35/length);
      }
    }
    if(valid(inset))return inset;
  }
  return best;
}
static QImage warp(const QImage &im,const QPolygonF &quad){
  auto q=QTransform::fromScale(im.width(),im.height()).map(quad);
  auto edge=[&](int i){return QLineF(q[i],q[(i+1)%4]).length();};
  int w=qRound(qMax(edge(0),edge(2))),h=qRound(qMax(edge(1),edge(3)));
  if(w<2 || h<2 || w>30000 || h>30000 || qint64(w)*h>64000000)return {};
  QTransform transform;
  if(!QTransform::quadToQuad(q,QTransform::fromScale(w,h).map(full()),transform))return {};
  QImage out(w,h,QImage::Format_RGB32);
  if(out.isNull())return {};
  out.fill(Qt::white);
  QPainter p(&out);p.setRenderHint(QPainter::SmoothPixmapTransform);
  p.setTransform(transform);p.drawImage(QRectF(im.rect()),im,QRectF(im.rect()));p.end();
  return out;
}
static int light(QRgb c){return (77*qRed(c)+150*qGreen(c)+29*qBlue(c))>>8;}
// Estimate local paper brightness from the upper quartile of each tile.
// Blend adjacent estimates to avoid visible boundaries across a shadow.
QImage prepare(const QImage &im,const QPolygonF &q,const Options &opt,const std::atomic_bool *cancel){
  auto stopped=[&]{return cancel && cancel->load();};
  if(im.isNull() || !valid(q) || stopped())return {};
  auto out=warp(im,q);
  if(out.isNull() || stopped())return {};
  if(opt.mode==Original && opt.contrast==0 && opt.light==0 && !opt.trim)return out;
  int w=out.width(),h=out.height(),tile=qMax(12,qMin(w,h)/24);
  int nx=(w+tile-1)/tile,ny=(h+tile-1)/tile;
  QVector<int> bg(nx*ny,255);
  if(opt.mode!=Original && opt.clean){
    for(int j=0;j<ny;j++){
      if(stopped())return {};
      for(int i=0;i<nx;i++){
        int hist[256]={},n=0;
        for(int y=j*tile;y<qMin(h,(j+1)*tile);y+=2){
          auto row=reinterpret_cast<const QRgb*>(out.constScanLine(y));
          for(int x=i*tile;x<qMin(w,(i+1)*tile);x+=2){++hist[light(row[x])];++n;}
        }
        int target=(n*3+3)/4,k=0;
        while(k<255 && (target-=hist[k])>0)k++;
        bg[j*nx+i]=qMax(80,k);
      }
    }
  }
  QVector<int> cols(w),rows(h);
  // A resampled page edge can retain a thin strip of the desk.
  const int rim=q==full()?0:qBound(2,qMin(w,h)/160,24);
  for(int y=0;y<h;y++){
    if(stopped())return {};
    auto row=reinterpret_cast<QRgb*>(out.scanLine(y));
    double fy=qMax(0.,(y+.5)/tile-.5);int a=int(fy),b=qMin(ny-1,a+1);fy-=a;
    for(int x=0;x<w;x++){
      double fx=qMax(0.,(x+.5)/tile-.5);int l=int(fx),r=qMin(nx-1,l+1);fx-=l;
      int local=qRound((1-fy)*((1-fx)*bg[a*nx+l]+fx*bg[a*nx+r])+fy*((1-fx)*bg[b*nx+l]+fx*bg[b*nx+r]));
      int paper=255-(255-local)*opt.clean/100;
      auto adjust=[&](int v){return 128+(v-128)*(100+opt.contrast)/100+2*opt.light;};
      auto channel=[&](int v){
        if(opt.mode!=Original)v=qBound(0,v*292/paper-25,255);
        if(opt.mode==Board)v=255-(255-v)*3/2;
        return qBound(0,adjust(v),255);
      };
      auto c=row[x];
      if(opt.mode==Binary || opt.mode==Gray){
        int v=opt.mode==Binary?(adjust(light(c))*100<paper*81?0:255):channel(light(c));
        row[x]=qRgb(v,v,v);
      }else row[x]=qRgb(channel(qRed(c)),channel(qGreen(c)),channel(qBlue(c)));
      if(opt.trim && x>=rim && x<w-rim && y>=rim && y<h-rim && light(row[x])<224){++cols[x];++rows[y];}
    }
  }
  if(opt.trim){
    int left=0,right=w-1,top=0,bottom=h-1;
    while(left<w && cols[left]<2)++left;
    while(right>=0 && cols[right]<2)--right;
    while(top<h && rows[top]<2)++top;
    while(bottom>=0 && rows[bottom]<2)--bottom;
    if(right-left>8 && bottom-top>8){
      int pad=qMax(3,qMin(w,h)/50);
      auto rect=QRect(QPoint(left,top),QPoint(right,bottom)).adjusted(-pad,-pad,pad,pad)&out.rect();
      if(rect!=out.rect())return out.copy(rect);
    }
  }
  return out;
}

namespace {
class Corners final : public QWidget {
  QImage image;
  int active=0;
  bool dragging=false;
  QRectF target() const {
    QSizeF size=image.size();
    size.scale(QSizeF(qMax(1,width()-32),qMax(1,height()-32)),Qt::KeepAspectRatio);
    QRectF rect(QPointF(),size);
    rect.moveCenter(QPointF(width()/2.,height()/2.));return rect;
  }
  QPolygonF display() const{
    auto r=target();
    QTransform t;t.translate(r.left(),r.top()).scale(r.width(),r.height());
    return t.map(points);
  }
  void setPoint(QPointF p){
    auto rect=target();
    auto q=points;
    q[active]={qBound(0.,(p.x()-rect.x())/rect.width(),1.),
               qBound(0.,(p.y()-rect.y())/rect.height(),1.)};
    if(valid(q)){points=q;update();changed();}
  }
  void paintEvent(QPaintEvent*)override{
    QPainter p(this);p.fillRect(rect(),QColor("#10161f"));
    p.setRenderHints(QPainter::Antialiasing|QPainter::SmoothPixmapTransform);
    p.drawImage(target(),image);
    auto polygon=display();
    QPainterPath mask;mask.addRect(target());mask.addPolygon(polygon);mask.closeSubpath();
    p.fillPath(mask,QColor(6,15,32,140));
    p.setPen(QPen(QColor("#1579ea"),2));p.drawPolygon(polygon);
    for(int i=0;i<4;i++){
      p.setPen(QPen(Qt::white,2));p.setBrush(QColor(i==active && hasFocus()?"#0758b0":"#1376d8"));
      p.drawEllipse(polygon[i],10,10);
      p.setPen(Qt::white);p.drawText(QRectF(polygon[i]-QPointF(10,10),QSizeF(20,20)),Qt::AlignCenter,QString::number(i+1));
    }
  }
  void mousePressEvent(QMouseEvent *e)override{
    if(e->button()!=Qt::LeftButton)return;
    auto polygon=display();
    for(int i=0;i<4;i++)if(QLineF(e->position(),polygon[i]).length()<21){
      active=i;dragging=true;setFocus();update();break;
    }
  }
  void mouseMoveEvent(QMouseEvent *e)override{
    if(dragging){setPoint(e->position());return;}
    bool handle=false;
    for(auto pt:display())if(QLineF(pt,e->position()).length()<21)handle=true;
    setCursor(handle?Qt::OpenHandCursor:Qt::ArrowCursor);
  }
  void mouseReleaseEvent(QMouseEvent *e)override{
    if(dragging && e->button()==Qt::LeftButton){dragging=false;setPoint(e->position());}
  }
  void keyPressEvent(QKeyEvent *e)override{
    int key=e->key();
    if(key>=Qt::Key_1 && key<=Qt::Key_4){active=key-Qt::Key_1;update();return;}
    QPointF dir((key==Qt::Key_Right)-(key==Qt::Key_Left),(key==Qt::Key_Down)-(key==Qt::Key_Up));
    if(!dir.isNull()){setPoint(display()[active]+dir*(e->modifiers()&Qt::ShiftModifier?10:1));return;}
    QWidget::keyPressEvent(e);
  }
public:
  QPolygonF points=full();
  std::function<void()> changed;
  explicit Corners(QImage im):image(std::move(im)){
    setMinimumSize(140,130);setMouseTracking(true);setFocusPolicy(Qt::StrongFocus);
    setAccessibleName("Esquinas del papel. Selecciona de 1 a 4 y mueve con las flechas.");
    setToolTip("Arrastra las esquinas o pulsa 1–4 y usa las flechas. Mayús acelera el movimiento.");
  }
};

QImage process(QWidget *parent,QImage source,QPolygonF corners,Options opt){
  QImage result;
  std::atomic_bool cancel{false};
  QProgressDialog wait("Preparando documento…","Cancelar",0,0,parent);
  wait.setWindowModality(Qt::ApplicationModal);
  QEventLoop loop;
  struct Worker final : QThread {
    std::function<void()> job;
    void run() override {job();}
  } task;
  task.job=[&]{result=prepare(source,corners,opt,&cancel);};
  QObject::connect(&wait,&QProgressDialog::canceled,&loop,[&]{cancel=true;});
  QObject::connect(&task,&QThread::finished,&loop,&QEventLoop::quit,Qt::QueuedConnection);
  // Block a second Apply while the background task is running.
  wait.setMinimumDuration(0);wait.setValue(0);wait.show();
  task.start();loop.exec();task.wait();
  wait.hide();
  if(cancel)return {};
  if(result.isNull())QMessageBox::warning(parent,"Preparar documento",
      "No se pudo procesar la selección. Ajusta las esquinas o reduce la imagen. El límite es de 64 megapíxeles y 30 000 píxeles por lado.");
  return result;
}
}

QImage edit(QWidget *parent,const QImage &source,bool layers,std::function<bool(const QImage&)> exportCopy){
  if(source.isNull())return {};
  QDialog d(parent);d.setWindowTitle("DOCapture · Preparar documento");
  Dialogs::size(d,1160,810);
  auto root=new QVBoxLayout(&d);
  root->setContentsMargins(14,12,14,12);root->setSpacing(9);
  auto thumb=small(source,1100);
  thumb.setDevicePixelRatio(1);
  Corners original(thumb);
  auto detected=detect(thumb);
  if(!detected.isEmpty())original.points=detected;
  auto views=new QHBoxLayout;root->addLayout(views,1);
  Dialogs::Preview result;
  result.setAccessibleName("Documento corregido");
  auto pane=[&](QString text,QWidget *view){
    auto col=new QVBoxLayout;views->addLayout(col,1);
    auto label=Dialogs::label(text,"heading");col->addWidget(label);col->addWidget(view,1);
  };
  pane("Original · ajusta las esquinas",&original);
  pane("Resultado",&result);
  auto controls=new QHBoxLayout;root->addLayout(controls);
  QPushButton autoPage("Detectar hoja"),reset("Imagen completa");
  autoPage.setAutoDefault(false);reset.setAutoDefault(false);
  controls->addWidget(&autoPage);controls->addWidget(&reset);
  controls->addStretch();
  QComboBox mode;mode.setAccessibleName("Acabado del documento");
  mode.addItems({"Solo perspectiva","Documento","Grises","Blanco y negro","Pizarra blanca"});
  mode.setCurrentIndex(Document);
  controls->addWidget(&mode);
  QCheckBox trim("Recortar márgenes");
  trim.setToolTip("Elimina los bordes claros dejando una pequeña separación alrededor del contenido.");
  controls->addWidget(&trim);
  auto sliders=new QGridLayout;root->addLayout(sliders);
  QSlider clean(Qt::Horizontal),brightness(Qt::Horizontal),contrast(Qt::Horizontal);
  auto add=[&](QString text,QSlider &slider,int i,int min,int max,int value){
    auto label=new QLabel(text);label->setBuddy(&slider);
    slider.setRange(min,max);slider.setValue(value);slider.setAccessibleName(text);
    auto amount=new QLabel;amount->setMinimumWidth(amount->fontMetrics().horizontalAdvance("100 %"));
    auto update=[amount](int v){amount->setText(QString::number(v)+" %");};
    update(value);QObject::connect(&slider,&QSlider::valueChanged,amount,update);
    sliders->addWidget(label,i,0);sliders->addWidget(&slider,i,1);sliders->addWidget(amount,i,2);
  };
  add("Reducir sombras",clean,0,0,100,100);
  add("Brillo",brightness,1,-50,50,0);
  add("Contraste",contrast,2,-50,50,0);
  auto hint=Dialogs::label(detected.isEmpty()?"Sin contorno claro. Ajusta los cuatro puntos a mano.":
      "Hoja detectada. Arrastra los puntos o selecciona una esquina con 1–4 y usa las flechas.");
  root->addWidget(hint);
  if(layers)root->addWidget(Dialogs::label("Aplicar combina las capas visibles. Exportar copia conserva el proyecto editable."));
  auto footer=Dialogs::footer(d,root,"Aplicar",false);
  auto save=footer->addButton("Exportar copia…",QDialogButtonBox::ActionRole);
  auto ok=footer->button(QDialogButtonBox::Ok);
  auto options=[&]{return Options{Mode(mode.currentIndex()),brightness.value(),contrast.value(),clean.value(),trim.isChecked()};};
  QTimer timer;timer.setSingleShot(true);
  auto refresh=[&]{
    auto im=prepare(thumb,original.points,options());
    result.display(im);ok->setEnabled(!im.isNull());save->setEnabled(!im.isNull());
  };
  auto schedule=[&]{clean.setEnabled(mode.currentIndex()!=Original);timer.start(80);};
  original.changed=schedule;
  QObject::connect(&timer,&QTimer::timeout,&d,refresh);
  for(auto slider:{&clean,&contrast,&brightness})QObject::connect(slider,&QSlider::valueChanged,&d,schedule);
  QObject::connect(&mode,&QComboBox::currentIndexChanged,&d,schedule);
  QObject::connect(&trim,&QCheckBox::toggled,&d,schedule);
  QObject::connect(&autoPage,&QPushButton::clicked,&d,[&]{
    if(detected.isEmpty()){hint->setText("Sin contorno claro. Ajusta las esquinas a mano.");return;}
    original.points=detected;original.update();refresh();hint->setText("Se han recuperado los bordes detectados.");
  });
  QObject::connect(&reset,&QPushButton::clicked,&d,[&]{
    original.points=full();original.update();refresh();hint->setText("Se utiliza la imagen completa.");
  });
  QImage output;
  QObject::connect(save,&QPushButton::clicked,&d,[&]{
    auto im=process(&d,source,original.points,options());
    if(!im.isNull() && exportCopy(im))hint->setText("Copia exportada. Cierra con Cancelar para conservar el original.");
  });
  QObject::connect(footer,&QDialogButtonBox::accepted,&d,[&]{
    if(layers && QMessageBox::question(&d,"Combinar capas",
      "El resultado será una sola imagen. Las capas ocultas quedarán fuera. Podrás recuperar todas las capas con Ctrl + Z durante esta sesión. ¿Aplicar?",
      QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
    output=process(&d,source,original.points,options());
    if(!output.isNull())d.accept();
  });
  refresh();
  return d.exec()==QDialog::Accepted?output:QImage{};
}
}
