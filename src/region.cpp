#include "detect.h"
#include "region.h"
#include <algorithm>
namespace {
constexpr int Left = 1, Right = 2, Top = 4, Bottom = 8, MoveArea = 16,
              NewArea = 32;
QRect bounded(QRect r, QSize s) {
  r.moveLeft(std::clamp(r.left(), 0, s.width() - r.width()));
  r.moveTop(std::clamp(r.top(), 0, s.height() - r.height()));
  return r;
}
QIcon selectionIcon(int action,bool primary){
  QIcon icon;
  for(int scale:{1,2,3}){
    QPixmap pm(22*scale,18*scale);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.scale(.75*scale,.75*scale);
    p.setPen(QPen(QColor(primary?"#081c35":"#cfe5ff"),2,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
    auto line=[&](int a,int b,int c,int d){p.drawLine(a,b,c,d);};
    auto box=[&](int x,int y,int w,int h){p.drawRoundedRect(QRectF(x,y,w,h),2,2);};
    switch(action){
    case Region::Edit:
      p.drawPolygon(QPolygon{{3,21},{4,16},{17,3},{21,7},{8,20}});
      line(14,6,18,10);break;
    case Region::Copy:
      box(8,8,13,13);p.drawPolyline(QPolygon{{5,16},{3,16},{3,3},{16,3},{16,5}});break;
    case Region::Save:
      p.drawPolygon(QPolygon{{3,3},{16,3},{21,8},{21,21},{3,21}});
      line(8,3,8,9);line(8,9,15,9);line(15,9,15,3);box(7,14,10,7);break;
    case Region::Pin:
      p.drawPolygon(QPolygon{{7,3},{17,3},{16,10},{20,15},{4,15},{8,10}});
      line(12,15,12,22);break;
    case Region::Ocr:
      for(int x:{3,21})for(int y:{3,21}){
        line(x,y,x+(x==3?4:-4),y);line(x,y,x,y+(y==3?4:-4));
      }
      line(8,8,16,8);line(12,8,12,16);break;
    case Region::Lens:
      p.drawEllipse(QPoint(10,10),7,7);line(15,15,21,21);
      p.drawEllipse(QPoint(10,10),2,2);break;
    case Region::QuickText:
      box(4,5,16,16);box(9,2,6,5);line(8,12,16,12);line(8,16,13,16);break;
    default:line(5,5,19,19);line(5,19,19,5);
    }
    p.end();pm.setDevicePixelRatio(scale);icon.addPixmap(pm);
  }
  return icon;
}
} // namespace
Region::Region(QImage img, QRect last, bool quick, bool scrolling)
    : QDialog(nullptr, Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint),
      source(std::move(img)), previous(last) {
  fast=quick;series=scrolling;
  source.setDevicePixelRatio(1);
  if (!source.rect().contains(previous))
    previous = {};
  setMouseTracking(true);
  setCursor(Qt::CrossCursor);
  setWindowTitle("Seleccionar región");
  bar = new QWidget(this);
  bar->setObjectName("quick");
  bar->setCursor(Qt::ArrowCursor);
  bar->setStyleSheet(
      "#quick{background:#18212b;border:1px solid #546477;border-radius:10px;} "
      "QPushButton{padding:7px 9px;color:#edf4ff;background:#293544;border:1px solid #405065;border-radius:6px;}"
      "QPushButton:hover{background:#374a60;border-color:#7392b8;}"
      "QPushButton#primary{background:#60a5fa;color:#081c35;border-color:#74b2fd;}"
      "QPushButton#primary:hover{background:#91c5ff;}"
      "QPushButton:pressed{border-color:white;}");
  const QStringList hints={"Editar en DOCapture · Intro","Copiar imagen · Ctrl+C",
    "Guardar imagen · Ctrl+S","Fijar sobre el escritorio · F","Reconocer texto · O",
    "Seleccionar texto con OCR · L","Copiar texto reconocido · T"};
  for (auto pair :
       {qMakePair("Editar", int(Edit)), qMakePair("Copiar", int(Copy)),
        qMakePair("Guardar", int(Save)), qMakePair("Fijar", int(Pin)),
        qMakePair("OCR", int(Ocr)), qMakePair("OCR por zonas", int(Lens)),
        qMakePair("Copiar texto", int(QuickText)), qMakePair("Cancelar", 0)}) {
    if(series && pair.second!=Edit && pair.second!=0)continue;
    auto b = new QPushButton(quick && pair.second == Edit ? "Copiar texto"
                                                          : pair.first);
    if (quick && pair.second == QuickText) {
      delete b;
      continue;
    }
    b->setFocusPolicy(Qt::NoFocus);
    b->setAutoDefault(false);
    if (pair.second == Edit)
      b->setObjectName("primary");
    b->setParent(bar);
    const int action=quick && pair.second==Edit?int(QuickText):pair.second;
    b->setIcon(selectionIcon(action,pair.second==Edit));
    b->setIconSize({22,18});
    b->setAccessibleName(b->text());
    b->setToolTip(!action?"Cancelar · Esc":quick && pair.second==Edit?
      "Copiar texto reconocido · Intro":hints.at(action-Edit));
    if(series && action==Edit){
      b->setText("Iniciar desplazamiento");
      b->setAccessibleName(b->text());
      b->setToolTip("Desplázate hacia abajo y detente unos 5 s para revisar · Intro");
    }
    b->ensurePolished();
    connect(b, &QPushButton::clicked, this,
            [this, pair] { finish(pair.second); });
  }

  bar->hide();
}
QRectF Region::viewport(QRect screen,QRect desktop,QSize image) {
  if(desktop.isEmpty() || image.isEmpty()) return {};
  const double scale=double(desktop.width())/image.width();
  if(qAbs(image.height()*scale-desktop.height())>1.) return {};
  return QRectF(desktop.topLeft()-screen.topLeft(),desktop.size());
}
int Region::pick(bool workspace) {
  auto screens=qApp->screens();
  QRect desktop;
  for(auto s:screens) desktop|=s->geometry();
  // Unknown portal layouts keep a single, aspect-correct overview.
  if(!workspace || screens.size()<2 || viewport(screens.first()->geometry(),desktop,source.size()).isEmpty()){
    setWindowState(Qt::WindowFullScreen);
    return exec();
  }
  QList<Region*> views{this};
  for(int i=1;i<screens.size();++i) views<<new Region(source,previous,fast,series);
  QEventLoop loop;
  int action=Rejected;
  bool complete=false;
  connect(qApp,&QGuiApplication::screenRemoved,&loop,&QEventLoop::quit);
  connect(qApp,&QGuiApplication::screenAdded,&loop,&QEventLoop::quit);
  for(int i=0;i<screens.size();++i){
    auto s=screens[i];
    auto view=views[i];
    if(elements) view->detectElements();
    view->peers=views;
    view->active=i==0;
    view->marker=marker;
    view->desktopFrame=viewport(s->geometry(),desktop,source.size());
    view->setScreen(s);
    view->setGeometry(s->geometry());
    connect(s,&QScreen::geometryChanged,&loop,&QEventLoop::quit);
    connect(view,&QDialog::finished,&loop,[&](int result){action=result;complete=true;loop.quit();});
    view->showFullScreen();
  }
  if(!complete) loop.exec();
  for(auto v:views){ v->peers.clear(); v->hide(); }
  for(auto v:views) if(v!=this) delete v;
  return action;
}
void Region::share(){
  for(auto v:peers) if(v!=this){
    v->marker=marker;
    v->loupe=loupe;
    v->proposal=proposal;
    v->area=area;
    v->active=false;
    v->highlighted=0;
    v->hover=v->mapFromGlobal(mapToGlobal(hover));
    v->bar->hide();
    v->update();
  }
}
QRectF Region::frame() const {
  if(!desktopFrame.isEmpty()) return desktopFrame;
  auto s = QSizeF(source.size()).scaled(size(), Qt::KeepAspectRatio);
  return QRectF((width() - s.width()) / 2, (height() - s.height()) / 2,
                s.width(), s.height());
}
QPoint Region::pixel(QPointF p) const {
  auto f = frame();
  auto q = (p - f.topLeft()) * (source.width() / f.width());
  return {qBound(0, qRound(q.x()), source.width()),
          qBound(0, qRound(q.y()), source.height())};
}
QRectF Region::displayArea() const {
  auto f = frame();
  double m = f.width() / source.width();
  return QRectF(f.topLeft() + QPointF(area.topLeft()) * m,
                QSizeF(area.size()) * m);
}
int Region::hit(QPointF p) const {
  auto r = displayArea();
  if(area.isEmpty())return NewArea;
  auto axis=[](double pos,double lo,double hi,int first,int last){
    const auto a=qAbs(pos-lo),b=qAbs(pos-hi);
    if(qMin(a,b)>8)return 0;
    if(hi-lo<16 && qAbs(pos-(lo+hi)/2)<qMin(a,b))return 0;
    return a<=b?first:last;
  };
  if(!r.adjusted(-8,-8,8,8).contains(p))return NewArea;
  int edge=axis(p.x(),r.left(),r.right(),Left,Right) |
           axis(p.y(),r.top(),r.bottom(),Top,Bottom);
  return edge?edge:(r.contains(p)?MoveArea:NewArea);
}
void Region::updatePointer(QPointF p){
  int h=drag?drag:hit(p);
  auto shape=h==MoveArea?Qt::SizeAllCursor:
             h==NewArea?Qt::CrossCursor:
             h==Left || h==Right?Qt::SizeHorCursor:
             h==Top || h==Bottom?Qt::SizeVerCursor:
             h==(Left|Top) || h==(Right|Bottom)?Qt::SizeFDiagCursor:Qt::SizeBDiagCursor;
  if(cursor().shape()!=shape)setCursor(shape);
  highlighted=h;
}
void Region::layoutBar() {
  if(!peers.isEmpty() && !drag && !area.isEmpty()){
    Region *owner=this;
    double best=0;
    for(auto v:peers){
      auto part=v->displayArea().intersected(v->rect());
      if(!part.isEmpty() && part.width()*part.height()>best){owner=v;best=part.width()*part.height();}
    }
    for(auto v:peers){
      v->active=v==owner;
      v->bar->hide();
      v->update();
    }
    if(owner!=this){owner->layoutBar();return;}
  }
  if(drag || area.isEmpty()){bar->hide();return;}
  const auto buttons=bar->findChildren<QPushButton*>(Qt::FindDirectChildrenOnly);
  // Keep the labels and center each row inside the current monitor.
  QList<QList<QPushButton*>> rows;
  QList<int> widths;
  int rowHeight=0;
  // Prefer 4+4 or 3+3+2 over leaving Cancel alone on a new line.
  for(int count=1;count<=buttons.size();++count){
    rows.clear(); widths.clear();
    int start=0;
    for(int row=0;row<count;++row){
      int length=buttons.size()/count+(row<buttons.size()%count);
      rows.append(buttons.mid(start,length));
      int w=4*(length-1);
      for(auto b:rows.last()){
        auto size=b->sizeHint();
        rowHeight=qMax(rowHeight,size.height());
        w+=size.width();
      }
      widths.append(w);
      start+=length;
    }
    if(*std::max_element(widths.cbegin(),widths.cend())<=width()-24)break;
  }
  const int widest=*std::max_element(widths.cbegin(),widths.cend());
  bar->resize(widest+12,8+int(rows.size())*(rowHeight+4));
  for(int i=0;i<rows.size();++i){
    int x=6+(widest-widths[i])/2;
    for(auto b:rows[i]){
      b->setGeometry(x,6+i*(rowHeight+4),b->sizeHint().width(),rowHeight);
      x+=b->width()+4;
    }
  }
  bar->show();
  auto r = displayArea();
  int y = int(r.bottom()) + 14;
  if (y + bar->height() > height())
    y = int(r.top()) - bar->height() - 14;
  if (y < 0)
    y = height() - bar->height() - 10;
  bar->move(qBound(0, int(r.center().x()) - bar->width() / 2,
                   qMax(0, width() - bar->width())),
            qMax(0,y));
  update();
}
void Region::resizeEvent(QResizeEvent *) { layoutBar(); }
void Region::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.fillRect(rect(), Qt::black);
  p.drawImage(frame(), source);
  auto r = displayArea();
  QPainterPath shade;
  shade.addRect(rect());
  bool preview=elements && !drag && area.isEmpty() && !proposal.isEmpty();
  if(preview) {
    double scale=frame().width()/source.width();
    r=QRectF(frame().topLeft()+proposal.topLeft()*scale,QSizeF(proposal.size())*scale);
  }
  if (!area.isEmpty() || preview) shade.addRect(r);
  p.fillPath(shade, QColor(3, 10, 19, 139));
  if(!elements){
    p.save();
    p.setClipRect(frame());
    QPen guide(QColor(160,220,255,215),1,Qt::DashLine,Qt::FlatCap);
    guide.setDashPattern({5,4});
    p.setPen(guide);
    if(area.isEmpty()){
      if(frame().contains(hover)){
        p.drawLine(0,hover.y(),width(),hover.y());
        p.drawLine(hover.x(),0,hover.x(),height());
      }
    }else{
      p.setClipPath(shade,Qt::IntersectClip);
      for(double x:{r.left(),r.right()})p.drawLine(QLineF(x,0,x,height()));
      for(double y:{r.top(),r.bottom()})p.drawLine(QLineF(0,y,width(),y));
    }
    p.restore();
  }
  if(preview){p.setPen(QPen(QColor("#60a5fa"),2));p.drawRect(r);}
  if (!area.isEmpty()) {
    p.setPen(QPen(QColor("#60a5fa"), 2));
    p.drawRect(r);
    for (auto i : {r.left(), r.center().x(), r.right()})
      for (auto j : {r.top(), r.center().y(), r.bottom()})
        if (i != r.center().x() || j != r.center().y())
        {
          int id=(i==r.left()?Left:i==r.right()?Right:0) |
                 (j==r.top()?Top:j==r.bottom()?Bottom:0);
          bool hot=id==highlighted;
          if(hot)p.fillRect(QRectF(i-6,j-6,12,12),QColor("#082f49"));
          p.fillRect(QRectF(i-4,j-4,8,8),hot?QColor("#38bdf8"):QColor(Qt::white));
        }
  }
  auto badge = [&](QRect box, QString s) {
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#172532"));
    p.drawRoundedRect(box, 6, 6);
    p.setPen(QColor("#dbeafe"));
    p.drawText(box, Qt::AlignCenter, s);
  };
  if (area.isEmpty()) {
    QString text="Arrastra · M Lupa · X Mira · Ctrl+A Todo · Esc Salir";
    if(elements) text="Clic para seleccionar · Rueda para cambiar de nivel · Arrastra para recortar · Esc";
    if(!previous.isEmpty()) text+=" · R Repetir";
    int w=qMin(width()-10,p.fontMetrics().horizontalAdvance(text)+28);
    badge(QRect((width()-w)/2,elements && hover.y()<70?height()-56:18,w,38),p.fontMetrics().elidedText(text,Qt::ElideRight,w-12));
  }
  else
    badge(QRect(qBound(0, int(r.left()), qMax(0, width() - 180)),
                r.top() > 43 ? r.top() - 38 : r.top() + 8, 180, 29),
          QString("%1 × %2 px").arg(area.width()).arg(area.height()));
  if (active && loupe && (drag || area.isEmpty()) && frame().contains(hover)) {
    auto pos = pixel(hover);
    pos.setX(qMin(pos.x(), source.width() - 1));
    pos.setY(qMin(pos.y(), source.height() - 1));
    int u = hover.x() + 190 > width() ? hover.x() - 180 : hover.x() + 22,
        v = hover.y() + 210 > height() ? hover.y() - 201 : hover.y() + 22;
    QRect box(u, v, 155, 155);
    p.fillRect(box, Qt::black);
    p.drawImage(box, source, QRect(pos.x() - 15, pos.y() - 15, 31, 31));
    p.setPen(QPen(QColor("#60a5fa"), 2));
    p.setBrush(Qt::NoBrush);
    p.drawRect(box);
    const QPoint c=box.center();
    auto drawMarker=[&](QColor color,int thickness){
      p.setPen(QPen(color,thickness,Qt::SolidLine,Qt::FlatCap));
      if(marker!=Cross)
        p.drawRect(QRect(c-QPoint(3,3),QSize(6,6)));
      if(marker!=Square){
        int gap=marker==Both?6:3;
        for(int sign:{-1,1}){
          p.drawLine(c+QPoint(sign*gap,0),c+QPoint(sign*58,0));
          p.drawLine(c+QPoint(0,sign*gap),c+QPoint(0,sign*58));
        }
      }
    };
    drawMarker(QColor("#07101c"),3);
    drawMarker(QColor("#60a5fa"),1);
    auto label=QString("%1, %2  %3").arg(pos.x()).arg(pos.y()).arg(source.pixelColor(pos).name());
    int w=qMax(155,p.fontMetrics().horizontalAdvance(label)+16);
    badge(QRect(qBound(0,u,qMax(0,width()-w)),v+158,w,28),label);
  }
}
void Region::mousePressEvent(QMouseEvent *e) {
  if (e->button() == Qt::RightButton) {
    reject();
    return;
  }
  if (e->button() != Qt::LeftButton)
    return;
  drag = hit(e->position());
  anchor = pixel(e->position());
  if(elements && drag==NewArea && !proposal.contains(anchor))
    proposal=controlsAt(source,anchor).value(0);
  original = area;
  if (drag == NewArea)
    area = {};
  bar->hide();
  track(e->position());
}
void Region::track(QPointF p) {
  updatePointer(p);
  if(!drag && !area.isEmpty() && !peers.isEmpty()){hover=p.toPoint();update();return;}
  active=true;
  hover = p.toPoint();
  auto q = pixel(p);
  auto d = q - anchor;
  if (!drag) {
    if(elements && area.isEmpty()){
      auto found=controlsAt(source,q);
      if(found!=choices) level=0;
      choices=found;
      proposal=choices.value(level);
    }
  } else if (drag == MoveArea)
    area = bounded(original.translated(d), source.size());
  else if (drag == NewArea)
    area = QRect(qMin(anchor.x(), q.x()), qMin(anchor.y(), q.y()), qAbs(d.x()),
                 qAbs(d.y()));
  else {
    int l = original.left(), t = original.top(), r = l + original.width(),
        b = t + original.height();
    if (drag & Left)
      l = qBound(0, l + d.x(), r - 1);
    if (drag & Right)
      r = qBound(l + 1, r + d.x(), source.width());
    if (drag & Top)
      t = qBound(0, t + d.y(), b - 1);
    if (drag & Bottom)
      b = qBound(t + 1, b + d.y(), source.height());
    area = QRect(l, t, r - l, b - t);
  }
  share();
  update();
}
void Region::mouseMoveEvent(QMouseEvent *e) { track(e->position()); }
void Region::mouseReleaseEvent(QMouseEvent *e) {
  if (drag) {
    track(e->position());
    if(elements && drag==NewArea && (pixel(e->position())-anchor).manhattanLength()<4){
      area=proposal;
      share();
    }
    drag = 0;
    updatePointer(e->position());
    update();
    layoutBar();
  }
}
void Region::wheelEvent(QWheelEvent *e){
  if(!elements || drag || !area.isEmpty() || choices.size()<2 || !e->angleDelta().y()) return;
  level=(level+choices.size()+(e->angleDelta().y()<0?1:-1))%choices.size();
  proposal=choices.at(level);
  share();
  update();
}
void Region::finish(int code) {
  if(series && code && code!=Edit)return;
  if (!code)
    reject();
  else if (!area.isEmpty() && !drag)
    done(code);
}
void Region::keyPressEvent(QKeyEvent *e) {
  auto propagate=qScopeGuard([this]{updatePointer(hover);share();if(!area.isEmpty() && !drag) layoutBar();});
  if (e->key() == Qt::Key_Escape) {
    reject();
    return;
  }
  if (e->key()==Qt::Key_X && e->modifiers()==Qt::NoModifier) {
    if(!e->isAutoRepeat()) setMarker((marker+1)%3);
    return;
  }
  if (e->key() == Qt::Key_M) {
    loupe = !loupe;
    update();
    return;
  }
  if (drag)
    return;
  if (e->matches(QKeySequence::SelectAll))
    area = source.rect();
  else if (e->key() == Qt::Key_R && !previous.isEmpty())
    area = previous;
  else if (e->matches(QKeySequence::Copy))
    finish(Copy);
  else if (e->matches(QKeySequence::Save))
    finish(Save);
  else if (e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter)
    finish(Edit);
  else if (e->key() == Qt::Key_F)
    finish(Pin);
  else if (e->key() == Qt::Key_O)
    finish(Ocr);
  else if (e->key() == Qt::Key_L)
    finish(Lens);
  else if (e->key() == Qt::Key_T)
    finish(QuickText);
  else if (!area.isEmpty()) {
    int k = e->key(), step = (e->modifiers() & Qt::ShiftModifier) ? 10 : 1;
    QPoint d = QPoint((k == Qt::Key_Right) - (k == Qt::Key_Left),
                      (k == Qt::Key_Down) - (k == Qt::Key_Up)) *
               step;
    if (e->modifiers() & Qt::ControlModifier)
      area.setSize(
          QSize(qBound(1, area.width() + d.x(), source.width() - area.x()),
                qBound(1, area.height() + d.y(), source.height() - area.y())));
    else
      area = bounded(area.translated(d), source.size());
  }
  layoutBar();
}
PinWindow::PinWindow(QImage img)
    : QWidget(nullptr,
              Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint),
      image(std::move(img)) {
  setAttribute(Qt::WA_DeleteOnClose);
  setToolTip(
      "Arrastra para mover · Rueda para ampliar · Clic derecho para opciones");
  setWindowTitle("DOCapture · Referencia");
  auto s = image.size();
  if (s.width() > 640 || s.height() > 480)
    s.scale(640, 480, Qt::KeepAspectRatio);
  resize(s.expandedTo(QSize(32, 32)));
  setCursor(Qt::OpenHandCursor);
  connect(new QShortcut(QKeySequence("Esc"), this), &QShortcut::activated, this,
          &QWidget::close);
}
void PinWindow::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.fillRect(rect(), Qt::black);
  p.setRenderHint(QPainter::SmoothPixmapTransform);
  auto s = image.size().scaled(size(), Qt::KeepAspectRatio);
  p.drawImage(QRect((width() - s.width()) / 2, (height() - s.height()) / 2,
                    s.width(), s.height()),
              image);
  p.setPen(QColor("#60a5fa"));
  p.drawRect(rect().adjusted(0, 0, -1, -1));
}
void PinWindow::mousePressEvent(QMouseEvent *e) {
  if (e->button() == Qt::LeftButton) {
    offset = e->pos();
    windowHandle()->startSystemMove();
  }
}
void PinWindow::mouseMoveEvent(QMouseEvent *e) {
  if (e->buttons() & Qt::LeftButton)
    move(e->globalPosition().toPoint() - offset);
}
void PinWindow::wheelEvent(QWheelEvent *e) {
  auto s = size() * (e->angleDelta().y() > 0 ? 1.12 : 1 / 1.12);
  if (s.width() >= 24 && s.height() >= 24 && s.width() <= 4096 &&
      s.height() <= 4096)
    resize(s);
}
void PinWindow::contextMenuEvent(QContextMenuEvent *e) {
  QMenu m;
  m.addAction("Copiar imagen", this,
              [this] { qApp->clipboard()->setImage(image); });
  m.addAction("Transparencia", this,
              [this] { setWindowOpacity(windowOpacity() > .9 ? .6 : 1); });
  m.addAction("Cerrar", this, &QWidget::close);
  m.exec(e->globalPos());
}
