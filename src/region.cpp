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
} // namespace
Region::Region(QImage img, QRect last, bool quick)
    : QDialog(nullptr, Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint),
      source(std::move(img)), previous(last) {
  fast=quick;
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
      "QPushButton{padding:7px 10px;}");
  auto row = new QHBoxLayout(bar);
  row->setContentsMargins(6, 6, 6, 6);
  row->setSpacing(4);
  for (auto pair :
       {qMakePair("Editar", int(Edit)), qMakePair("Copiar", int(Copy)),
        qMakePair("Guardar", int(Save)), qMakePair("Fijar", int(Pin)),
        qMakePair("OCR", int(Ocr)), qMakePair("Lens", int(Lens)),
        qMakePair("Copiar texto", int(QuickText)), qMakePair("Cancelar", 0)}) {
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
    row->addWidget(b);
    connect(b, &QPushButton::clicked, this,
            [this, pair] { finish(pair.second); });
  }
  bar->adjustSize();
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
  for(int i=1;i<screens.size();++i) views<<new Region(source,previous,fast);
  QEventLoop loop;
  int action=Rejected;
  bool complete=false;
  connect(qApp,&QGuiApplication::screenRemoved,&loop,&QEventLoop::quit);
  connect(qApp,&QGuiApplication::screenAdded,&loop,&QEventLoop::quit);
  for(int i=0;i<screens.size();++i){
    auto s=screens[i];
    auto view=views[i];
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
    v->area=area;
    v->active=false;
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
  if (area.isEmpty() || !r.adjusted(-7, -7, 7, 7).contains(p))
    return NewArea;
  int edge = 0;
  if (qAbs(r.left() - p.x()) <= 6)
    edge |= Left;
  else if (qAbs(r.right() - p.x()) <= 6)
    edge |= Right;
  if (qAbs(r.top() - p.y()) <= 6)
    edge |= Top;
  else if (qAbs(r.bottom() - p.y()) <= 6)
    edge |= Bottom;
  return edge ? edge : MoveArea;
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
  bar->setVisible(!drag && !area.isEmpty());
  auto r = displayArea();
  int y = int(r.bottom()) + 14;
  if (y + bar->height() > height())
    y = int(r.top()) - bar->height() - 14;
  if (y < 0)
    y = height() - bar->height() - 10;
  bar->move(qBound(0, int(r.center().x()) - bar->width() / 2,
                   qMax(0, width() - bar->width())),
            y);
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
  if (!area.isEmpty())
    shade.addRect(r);
  p.fillPath(shade, QColor(3, 10, 19, 139));
  if (!area.isEmpty()) {
    p.setPen(QPen(QColor("#60a5fa"), 2));
    p.drawRect(r);
    for (auto i : {r.left(), r.center().x(), r.right()})
      for (auto j : {r.top(), r.center().y(), r.bottom()})
        if (i != r.center().x() || j != r.center().y())
          p.fillRect(QRectF(i - 4, j - 4, 8, 8), Qt::white);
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
    if(!previous.isEmpty()) text+=" · R Repetir";
    int w=qMin(width()-10,p.fontMetrics().horizontalAdvance(text)+28);
    badge(QRect((width()-w)/2,18,w,38),p.fontMetrics().elidedText(text,Qt::ElideRight,w-12));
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
  original = area;
  if (drag == NewArea)
    area = {};
  bar->hide();
  track(e->position());
}
void Region::track(QPointF p) {
  if(!drag && !area.isEmpty() && !peers.isEmpty()){hover=p.toPoint();return;}
  active=true;
  hover = p.toPoint();
  auto q = pixel(p);
  auto d = q - anchor;
  if (!drag) {
    int h = hit(p);
    setCursor(h == MoveArea             ? Qt::SizeAllCursor
              : h == NewArea            ? Qt::CrossCursor
              : h <= 2                  ? Qt::SizeHorCursor
              : h == Top || h == Bottom ? Qt::SizeVerCursor
              : h == 5 || h == 10       ? Qt::SizeFDiagCursor
                                        : Qt::SizeBDiagCursor);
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
    drag = 0;
    layoutBar();
  }
}
void Region::finish(int code) {
  if (!code)
    reject();
  else if (!area.isEmpty() && !drag)
    done(code);
}
void Region::keyPressEvent(QKeyEvent *e) {
  auto propagate=qScopeGuard([this]{share();if(!area.isEmpty() && !drag) layoutBar();});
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
