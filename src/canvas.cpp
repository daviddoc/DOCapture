#include "teaching.h"
#include <algorithm>
#include "lettering.h"
#include "dialogs.h"
#include "canvas.h"
#include <cmath>

static QFont fontFor(int w) {
  QFont f;
  f.setPixelSize(w * 5);
  f.setBold(true);
  return f;
}
static QFont lettering(const Mark &m){
  auto f=fontFor(m.width);
  if(m.type==Bubble && m.fontPixels) f.setPixelSize(m.fontPixels);
  if(m.type==Text){f.setBold(m.variant!=1);f.setItalic(m.variant==2);}
  return f;
}
void Canvas::bubbleFont(int size){
  if(dragging) return;
  bubblePixels=qBound(6,size,180);
  if(!movable(selected) || page.marks.at(selected).type!=Bubble) return;
  auto old=page;
  page.marks[selected].fontPixels=bubblePixels;
  commit(old);
}
QRectF Mark::bounds() const {
  if(type==Bubble || type==Text){
    if(!boxSize.isEmpty()) return QRectF(a,boxSize);
    if(text.contains('\n')){
      auto metrics=QFontMetricsF(lettering(*this));
      auto r=metrics.boundingRect(QRectF(0,0,10000,10000),Qt::AlignLeft,text);
      return QRectF(a-QPointF(0,metrics.ascent()),r.size()+QSizeF(24,18));
    }
  }
  if (type == Bubble)
    return QFontMetricsF(lettering(*this))
        .boundingRect(text)
        .translated(a)
        .adjusted(-12, -9, 12, 9);
  if (type == Text)
    return QFontMetricsF(lettering(*this)).boundingRect(text).translated(a);
  if (type == Step)
    return QRectF(a - QPointF(width * 4, width * 4),
                  QSizeF(width * 8, width * 8));
  if (type == Pen)
    return points.boundingRect();
  return QRectF(a, b).normalized();
}
QTransform Mark::transform() const {
  auto c=bounds().center();
  QTransform t;
  if(angle) t.translate(c.x(),c.y()).rotate(angle).translate(-c.x(),-c.y());
  return t;
}
void Mark::resizeTo(QRectF r){
  if(type==Bubble || type==Text){
    a=r.topLeft();
    boxSize=r.size().expandedTo(QSizeF(40,30));
  } else if(type==Step){
    width=qBound(1,qRound(qMax(r.width(),r.height())/8),36);
    a=r.center();
  } else if(type==Pen){
    auto old=bounds();
    for(auto &pt:points)
      pt=r.topLeft()+QPointF((pt.x()-old.left())*r.width()/qMax(.001,old.width()),
                             (pt.y()-old.top())*r.height()/qMax(.001,old.height()));
  } else { a=r.topLeft(); b=r.bottomRight(); }
}
void Canvas::shapeStyle(QColor fill,bool outline){
  int t=selected<0?tool:page.marks[selected].type;
  if(!Mark::shape(t) || dragging || (selected>=0 && !movable(selected))) return;
  if(!fill.isValid() || !fill.alpha()) outline=true;
  fills[t]=fill;
  noStroke[t]=!outline;
  if(selected<0){emit picked();return;}
  auto old=page;
  page.marks[selected].fill=fill;
  page.marks[selected].outline=outline;
  commit(old);
}
void Canvas::rotateMark(int degrees){
  if(dragging || !movable(selected) || !Mark::rotates(page.marks[selected].type)) return;
  auto old=page;
  page.marks[selected].angle=qBound(-360,degrees,360);
  commit(old);
}
void Canvas::nudge(QPointF by){
  if(dragging || !movable(selected)) return;
  auto old=page;
  int group=page.marks[selected].group;
  for(int i=0;i<page.marks.size();++i)
    if(i==selected || others.contains(i) || (group && page.marks[i].group==group)) page.marks[i].shift(by);
  commit(old);
}
void Mark::shift(QPointF d) {
  if(customPoint)control+=d;
  a += d;
  b += d;
  points.translate(d);
}
Canvas::Canvas() {
  setMinimumSize(250, 180);
  setFocusPolicy(Qt::StrongFocus);
  setMouseTracking(true);
  fills[Bubble]=QColor("#ffffff");
}
void Canvas::load(Page p) {
  cache={};key=0;
  emit replaced();
  dragging=false;
  before={};
  handle=-1;
  page = std::move(p);
  page.revision=++nextRevision;
  page.image.setDevicePixelRatio(1);
  past.clear();
  future.clear();
  zoom = 0;
  setMinimumSize(250, 180);
  use(Move);
  emit changed();
}
void Canvas::use(int t) {
  if (dragging) {
    page = before;
    dragging = false;
    before = {};
  }
  others.clear(); guides.clear(); selecting=false;marquee={};
  tool = t;
  selected = -1;
  crop = {};
  setCursor(t == Move ? Qt::ArrowCursor : t==Text || t==Bubble ? Qt::IBeamCursor : Qt::CrossCursor);
  update();
  emit picked();
}
void Canvas::select(int i) {
  // Notify observers once, with the final selection and style.
  { QSignalBlocker block(this);use(Move); }
  if (i >= 0 && i < page.marks.size()) {
    selected = i;
    ink = page.marks.at(i).color;
    widthPx = page.marks.at(i).width;
  }
  update();
  emit picked();
}
double Canvas::viewScale() const {
  if(zoom>0 || page.image.isNull())return zoom>0?zoom:1.;
  return qMin((width()-30.)/(page.image.width()+2*page.margin),
              (height()-30.)/(page.image.height()+2*page.margin));
}
void Canvas::updateViewSize(){
  QSize base(250,180);
  if(zoom>0 && !page.image.isNull()){
    const auto dim=page.image.size()+QSize(2*page.margin,2*page.margin);
    base=base.expandedTo(dim*zoom+QSize(30,30));
  }
  setMinimumSize(base);
  update();
}
void Canvas::adjust(double factor){
  if(page.image.isNull() || dragging)return;
  // Negative means native pixel size. Positive factors are relative to the current view.
  zoom=factor<0?1.:factor==0?0.:qBound(.001,viewScale()*factor,64.);
  updateViewSize();
}
void Canvas::commit(Page old) {
  page.revision=++nextRevision;
  past.append(old);
  if (past.size() > 50)
    past.removeFirst();
  future.clear();
  update();
  emit changed();
}
void Canvas::undo(bool redo) {
  if (dragging)
    return;
  auto &a = redo ? future : past;
  auto &b = redo ? past : future;
  if (a.empty())
    return;
  b.append(page);
  page = a.takeLast();
  use(Move);
  emit changed();
}
void Canvas::style(QColor c, int w) {
  ink = c;
  widthPx = w;
  if (movable(selected)) {
    auto old = page;
    page.marks[selected].color = c;
    page.marks[selected].width = w;
    commit(old);
  }
}
void Canvas::erase() {
  if (!movable(selected) || dragging)
    return;
  auto old = page;
  auto ids=selection();
  std::sort(ids.begin(),ids.end(),std::greater<int>());
  for(int id:ids) page.marks.removeAt(id);
  others.clear();
  selected = -1;
  commit(old);
}
static QLineF pivotHandle(const Mark &m,double ratio,QRectF image){
  auto r=m.bounds();
  double x=r.center().x(),y=r.center().y(),length=26/ratio;
  QList<QLineF> options={{x,r.top(),x,r.top()-length},{x,r.bottom(),x,r.bottom()+length},
    {r.right(),y,r.right()+length,y},{r.left(),y,r.left()-length,y}};
  double pad=6/ratio;
  auto safe=image.adjusted(pad,pad,-pad,-pad);
  for(auto line:options) if(safe.contains(m.transform().map(line.p2()))) return line;
  return {x,r.top(),x,r.top()+length};
}
static QList<QPointF> handles(const Mark &m) {
  if (m.type == Arrow || m.type == StrokeMark || m.type == Lens)
    return {m.a, m.b};
  if (m.type==Text || m.type==Bubble || m.type==Pen || m.type==Step || m.type == Box || m.type == Oval || m.type == Cover || m.type == Mosaic ||
      m.type == Blur || m.type == Focus || m.type == Picture ||
      m.type == TutorialMark || m.type == Highlight) {
    auto r = m.bounds();
    return {r.topLeft(), r.topRight(), r.bottomRight(), r.bottomLeft()};
  }
  return {};
}
QPointF Mark::point() const {
  if(customPoint)return control;
  if(type==Arrow){
    auto d=b-a;
    if(cubic())return a+d/3+QPointF(-d.y(),d.x())*.25;
    return (a+b)*.5+QPointF(-d.y(),d.x())*.35;
  }
  auto r=bounds();
  return {variant==1||variant==4?r.right()-9:r.left()+9,variant>=3?r.top()-14:r.bottom()+14};
}
QPointF Mark::secondPoint() const {
  if(!points.isEmpty())return points.first();
  auto d=b-a;return b-d/3-QPointF(-d.y(),d.x())*.25;
}
QPainterPath Mark::curve() const{
  QPainterPath path(a);
  if(cubic())path.cubicTo(point(),secondPoint(),b);else path.quadTo(point(),b);
  return path;
}
static QPainterPath bubblePath(const Mark &m){
  auto r=m.bounds();
  QPainterPath body;body.addRoundedRect(r,10,10);
  if(m.variant==2)return body;
  auto tip=m.point();
  QPainterPath tail;
  if(!m.customPoint){
    double side=m.variant==1||m.variant==4?-1:1;
    double x=side>0?r.left():r.right(),y=m.variant>=3?r.top()+4:r.bottom()-4;
    tail.moveTo(x+side*10,y);tail.lineTo(x+side*26,y);
  } else {
    if(r.contains(tip))return body;
    auto d=tip-r.center();
    bool vertical=qAbs(d.y())*r.width()>=qAbs(d.x())*r.height();
    auto base=r.center()+d*(vertical?r.height()/qMax(.001,2*qAbs(d.y())):r.width()/qMax(.001,2*qAbs(d.x())))*.80;
    QPointF span=vertical?QPointF(qMin(9.,r.width()*.22),0):QPointF(0,qMin(9.,r.height()*.22));
    if(vertical)base.setX(qBound(r.left()+span.x()+2,base.x(),r.right()-span.x()-2));
    else base.setY(qBound(r.top()+span.y()+2,base.y(),r.bottom()-span.y()-2));
    tail.moveTo(base-span);tail.lineTo(base+span);
  }
  tail.lineTo(tip);tail.closeSubpath();return body.united(tail);
}
struct ArrowPath { QPainterPath shaft,heads; };
static ArrowPath arrowPath(const Mark &m){
  ArrowPath path;
  const auto a=m.a,b=m.b;
  const int width=m.width,variant=m.variant;
  QPainterPath &line=path.shaft;
  line.moveTo(a);
  QPointF tangent=a;
  if(m.hasPoint()){
    line=m.curve();
    tangent=m.cubic()?m.secondPoint():m.point();
  } else if(variant==5){
    tangent={(a.x()+b.x())*.5,b.y()};
    line.lineTo(tangent.x(),a.y());
    line.lineTo(tangent);
    if(qFuzzyIsNull(b.x()-a.x()))tangent=a;
    line.lineTo(b);
  } else line.lineTo(b);
  auto head=[&](QPointF end,QPointF start){
    QLineF axis(end,start);
    if(axis.isNull())return;
    if(variant==6){
      axis.setLength(qMin(5.*width,axis.length()*.7));
      auto side=(axis.normalVector().p2()-end)*.45;
      path.heads.moveTo(end);path.heads.lineTo(axis.p2()+side);path.heads.lineTo(axis.p2()-side);
      path.heads.closeSubpath();
    } else {
      auto direction=axis.angle();
      axis.setLength(qMin(4.*width,axis.length()*.6));
      for(int off:{-28,28}){
        axis.setAngle(direction+off);
        path.heads.moveTo(end);path.heads.lineTo(axis.p2());
      }
    }
  };
  if(variant!=3)head(b,tangent);
  if(variant==1)head(a,b);
  return path;
}
bool Mark::hit(QPointF pos,double pad) const{
  auto q=transform().inverted().map(pos);
  if(type==StrokeMark && variant%16<3){
    QPainterPath path(a);path.lineTo(b);
    QPainterPathStroker pen;pen.setWidth(2*pad+width);
    return pen.createStroke(path).contains(q);
  }
  if(type==Lens)return QLineF(b,q).length()<12*width || QLineF(a,q).length()<6*width;
  if(type==Arrow){
    auto path=arrowPath(*this);
    QPainterPathStroker pen;pen.setWidth(2*pad+width);
    return pen.createStroke(path.shaft).contains(q) ||
           pen.createStroke(path.heads).contains(q) || (variant==6 && path.heads.contains(q));
  }
  if(type==Bubble && bubblePath(*this).contains(q))return true;
  return bounds().adjusted(-pad,-pad,pad,pad).contains(q);
}
QRectF Mark::extent() const {
  auto tr=transform();
  if(type==Bubble)return tr.map(bubblePath(*this)).boundingRect();
  if(type==Lens){
    double radius=12.*width,small=radius/(2+variant);
    return QRectF(a-QPointF(small,small),QSizeF(2*small,2*small)) |
           QRectF(b-QPointF(radius,radius),QSizeF(2*radius,2*radius));
  }
  if(type!=Arrow)return tr.mapRect(bounds());
  auto path=arrowPath(*this);
  auto line=path.shaft;
  line.addPath(path.heads);
  double pad=width*.5;
  return tr.map(line).boundingRect().adjusted(-pad,-pad,pad,pad);
}
void Canvas::paintAnnotation(QPainter &p,const Mark &m,int n,const QImage &bg) const {
    auto draw=[&](QPainter &p){
    p.save();
    p.setOpacity(m.opacity/100.);
    p.setPen(
        QPen(m.color, m.width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    auto r = m.bounds();
    p.setTransform(m.transform(),true);
    if(Mark::shape(m.type)){
      if(m.fill.isValid()) p.setBrush(m.fill);
      if(!m.outline) p.setPen(Qt::NoPen);
    }
    switch (m.type) {
    case TutorialMark: Teaching::symbol(p,m);break;
    case StrokeMark: Teaching::line(p,m);break;
    case Arrow: {
      if (m.variant == 2) {
        auto pen = p.pen();
        pen.setStyle(Qt::DashLine);
        p.setPen(pen);
      }
      const auto path=arrowPath(m);
      p.drawPath(path.shaft);
      p.setPen(QPen(m.color,m.width,Qt::SolidLine,Qt::RoundCap));
      if(m.variant==6)p.setBrush(m.color);
      p.drawPath(path.heads);
      break;
    }
    case Box:
      if (m.variant & 2) {
        p.save();
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, 65));
        p.drawRoundedRect(r.translated(m.width, m.width), m.width * 2,
                          m.width * 2);
        p.restore();
      }
      if (m.variant & 1)
        p.drawRoundedRect(r, m.width * 2, m.width * 2);
      else
        p.drawRect(r);
      break;
    case Oval:
      p.drawEllipse(r);
      break;
    case Cover:
      p.setRenderHint(QPainter::Antialiasing, false);
      p.fillRect(r.toAlignedRect(), Qt::black);
      break;
    case Pen:
      p.drawPolyline(m.points);
      break;
    case Step: {
      p.setPen(Qt::NoPen);
      p.setBrush(m.color);
      if (m.variant == 1)
        p.drawRoundedRect(r, m.width, m.width);
      else if (m.variant == 2)
        p.drawPolygon(QPolygonF{QPointF(r.center().x(), r.top()),
                                QPointF(r.right(), r.center().y()),
                                QPointF(r.center().x(), r.bottom()),
                                QPointF(r.left(), r.center().y())});
      else
        p.drawEllipse(r);
      auto label = page.label(n);
      auto font = fontFor(m.width);
      auto len = QFontMetricsF(font).horizontalAdvance(label);
      if (len > r.width() * .73)
        font.setPixelSize(
            qMax(1, int(font.pixelSize() * .73 * r.width() / len)));
      p.setFont(font);
      p.setPen(m.color.lightness() > 130 ? Qt::black : Qt::white);
      p.drawText(r, Qt::AlignCenter, label);
      break;
    }
    case Highlight: {
      auto color = m.color;
      color.setAlpha(100);
      p.fillRect(r, color);
      break;
    }
    case Bubble:
    case Text: {
      if(m.type==Bubble){
        auto body=bubblePath(m);
        p.drawPath(body);
        p.setPen(m.fill.isValid() && m.fill.alpha()>100 ?
                 QColor(m.fill.lightness()>130?"#111827":"#ffffff"):m.color);
      }
      auto font=lettering(m);
      if(!m.rich.isEmpty()){Lettering::paint(p,m,r,font);break;}
      p.setFont(font);
      if(m.boxSize.isEmpty() && !m.text.contains('\n')) p.drawText(m.a,m.text);
      else {
        auto inner=r.adjusted(6,4,-6,-4);
        int flags=Qt::AlignCenter|Qt::TextWrapAnywhere|Qt::TextWordWrap;
        while(font.pixelSize()>5 && p.boundingRect(inner,flags,m.text).height()>inner.height()){
          font.setPixelSize(font.pixelSize()-1);
          p.setFont(font);
        }
        p.drawText(inner,flags,m.text);
      }
      break;
    }
    case Lens: {
      double radius = m.width * 12., small = radius / (2 + m.variant);
      p.setPen(QPen(m.color, qMax(1, m.width / 2)));
      p.drawLine(m.a, m.b);
      p.drawEllipse(m.a, small, small);
      QRectF dest(m.b.x() - radius, m.b.y() - radius, 2 * radius, 2 * radius);
      QPainterPath circle;
      circle.addEllipse(dest);
      p.save();
      p.setClipPath(circle, Qt::IntersectClip);
      p.fillRect(dest, QColor("#131b25"));
      const auto sample=m.lensSource();
      p.drawImage(dest,bg,sample.translated(-sample.toAlignedRect().topLeft()));
      p.restore();
      p.drawEllipse(dest);
      break;
    }


    }
    p.restore();
    };
    if(m.shadow.enabled && m.type!=Picture){
      auto area=m.extent();
      if(m.hasPoint())area|=QRectF(m.transform().map(m.point()),QSizeF(1,1));
      if(m.cubic())area|=QRectF(m.transform().map(m.secondPoint()),QSizeF(1,1));
      double pad=(m.type==Arrow || m.type==StrokeMark)?6*m.width:m.width+4;
      m.shadow.paint(p,area.adjusted(-pad,-pad,pad,pad),page.image.size(),draw);
    }
    draw(p);
}
void Canvas::paintContent(QPainter &p, bool guide) const {
  p.drawImage(0,0,composite());
  p.setRenderHint(QPainter::Antialiasing);
  if (guide && movable(selected)) {
    p.save();
    auto mark=selectionBox(page);
    p.setPen(QPen(QColor("#60a5fa"),1.5/ratio));
    for(auto line:guides) p.drawLine(line);
    for(int id:selection()) if(multiple()){
      auto &part=page.marks.at(id);
      p.drawPolygon(part.transform().map(QPolygonF(part.bounds())));
    }
    p.setTransform(mark.transform(),true);
    p.setPen(QPen(Qt::white, 1 / ratio, Qt::DashLine));
    p.drawRect(mark.bounds().adjusted(-3/ratio,-3/ratio,3/ratio,3/ratio));
    if (tool == Move) {
      p.setPen(QPen(QColor("#162029"), 1 / ratio));
      p.setBrush(QColor("#60a5fa"));

      if(Mark::rotates(mark.type)){
        auto grip=pivotHandle(mark,ratio,page.image.rect());
        p.save();
        p.setPen(QPen(QColor("#2573c9"),1.5/ratio));
        p.setBrush(Qt::white);
        p.drawLine(grip);
        p.drawEllipse(grip.p2(),6/ratio,6/ratio);
        p.restore();
      }
      if(mark.hasPoint()){
        auto pt=mark.point();
        p.save();
        p.setPen(QPen(QColor("#60a5fa"),1.5/ratio,Qt::DashLine));
        if(mark.type==Arrow){p.drawLine(mark.a,pt);p.drawLine(mark.cubic()?mark.secondPoint():pt,mark.b);}
        p.setBrush(QColor("#ffc857"));p.setPen(QPen(QColor("#162029"),1/ratio));
        p.drawEllipse(pt,6/ratio,6/ratio);
        if(mark.cubic())p.drawEllipse(mark.secondPoint(),6/ratio,6/ratio);
        p.restore();
      }
      for (auto point : handles(mark))
        p.drawEllipse(point, 5 / ratio, 5 / ratio);
    }
    p.restore();
  }
}
QImage Canvas::renderImage() const {
  if (page.image.isNull())
    return {};
  QImage out(page.image.size()+QSize(2*page.margin,2*page.margin), QImage::Format_ARGB32_Premultiplied);
  out.fill(Qt::transparent);
  QPainter p(&out);
  p.translate(page.margin,page.margin);
  paintBackdrop(p);
  p.setClipRect(page.image.rect());
  paintContent(p);
  p.end();
  return out;
}
void Canvas::paintEvent(QPaintEvent *) {
  QPainter p(this);
  const bool light=qApp->property("lightTheme").toBool();
  p.fillRect(rect(), QColor(light?"#e1e7ef":"#11161e"));
  p.setPen(QColor(light?"#b5c2d2":"#303742"));
  if(grid) for (int y = 8; y < height(); y += 20)
    for (int i = 8; i < width(); i += 20)
      p.drawPoint(i, y);
  if (page.image.isNull()) {
    auto f=font();
    f.setBold(true);f.setPixelSize(18);
    p.setFont(f);p.setPen(QColor(light?"#1c314f":"#dce8f8"));
    int mid=height()/2;
    p.drawText(0,mid-42,width(),30,Qt::AlignCenter,"Empieza una captura");
    f.setPixelSize(13);f.setBold(false);p.setFont(f);p.setPen(QColor(light?"#405776":"#9eb2cc"));
    p.drawText(QRect(8,mid,width()-16,72),Qt::AlignHCenter|Qt::TextWordWrap,
               "Ctrl+N   Capturar     ·     Ctrl+O   Abrir     ·     Ctrl+V   Pegar");
    return;
  }
  QSizeF size = page.image.size()+QSize(2*page.margin,2*page.margin);
  size *= viewScale();
  frame = QRectF((width() - size.width()) / 2, (height() - size.height()) / 2,
                 size.width(), size.height());
  ratio = size.width() / (page.image.width()+2*page.margin);
  double inset=page.margin*ratio;
  frame.adjust(inset,inset,-inset,-inset);
  p.translate(frame.topLeft());
  p.scale(ratio, ratio);
  paintBackdrop(p);
  p.setClipRect(page.image.rect());
  p.setRenderHint(QPainter::SmoothPixmapTransform);
  paintContent(p, true);
  if(selecting){
    p.setBrush(QColor(48,142,255,42));p.setPen(QPen(QColor("#60a5fa"),1/ratio));
    p.drawRect(marquee);
  }
  if (!crop.isEmpty()) {
    QPainterPath path;
    path.addRect(page.image.rect());
    path.addRect(crop);
    p.fillPath(path, QColor(0, 0, 0, 145));
    p.setPen(QPen(QColor("#60a5fa"), 2 / ratio));
    p.drawRect(crop);
  }
}
QPointF Canvas::local(QPointF p) const {
  auto q = (p - frame.topLeft()) / ratio;
  return {qBound(0., q.x(), double(page.image.width())),
          qBound(0., q.y(), double(page.image.height()))};
}
void Canvas::editText(){
  if(!movable(selected)||multiple()||dragging)return;
  auto m=page.marks.at(selected);
  if(m.type!=Text && m.type!=Bubble)return;
  if(Lettering::edit(this,m,lettering(m))){
    auto old=page;
    page.marks[selected]=m;commit(old);
  }
}
void Canvas::contextMenuEvent(QContextMenuEvent *e){
  if(dragging || page.image.isNull())return;
  if(e->reason()==QContextMenuEvent::Mouse && frame.contains(e->pos())){
    int hit=-1;
    auto q=local(e->pos());
    for(int i=page.marks.size()-1;i>=0;--i)
      if(movable(i) && page.marks.at(i).hit(q,7/ratio)){hit=i;break;}
    if(!selection().contains(hit) && !(multiple() && selectionBox(page).bounds().contains(q)))select(hit);
  }
  emit contextRequested(e->globalPos());
}
void Canvas::mousePressEvent(QMouseEvent *e) {
  if (page.image.isNull() || !frame.contains(e->position()) ||
      e->button() != Qt::LeftButton || dragging)
    return;
  down = local(e->position());
  handle = -1;
  bool add=tool==Move && e->modifiers().testFlag(Qt::ControlModifier);
  if (!add && tool == Move && movable(selected)) {
    auto m=selectionBox(page);
    if(m.cubic() && QLineF(m.transform().map(m.secondPoint()),down).length()<8/ratio){
      handle=6;dragging=true;before=page;return;
    }
    if(m.hasPoint() && QLineF(m.transform().map(m.point()),down).length()<8/ratio){
      handle=5;dragging=true;before=page;return;
    }
    if(Mark::rotates(m.type) && QLineF(m.transform().map(pivotHandle(m,ratio,page.image.rect()).p2()),down).length()<9/ratio){
      handle=4;
      dragging=true;
      before=page;
      return;
    }
    auto points = handles(m);
    for (int i = 0; i < points.size(); ++i)
      if (QLineF(m.transform().map(points[i]), down).length() < 8 / ratio) {
        handle = i;
        dragging = true;
        before = page;
        return;
      }
  }
  if (tool == Move) {
    int hit=-1;
    double k = 7 / ratio;
    for (int i = page.marks.size() - 1; i >= 0; --i) {
      if (!movable(i)) continue;
      if(page.marks.at(i).hit(down,k)){
        hit=i;
        break;
      }
    }
    if(add){toggleSelection(hit);return;}
    if(hit<0 && multiple() && selectionBox(page).bounds().contains(down)) hit=selected;
    if(!multiple() || !selection().contains(hit)) select(hit);
    if (selected < 0) {
      selecting=dragging=true;before=page;marquee=QRectF(down,down);
      update();
      emit picked();
      return;
    }
  }
  before = page;
  dragging = true;
  if (tool == Move || tool == Crop)
    return;
  Mark m{tool, down, down, ink, widthPx, {}, {}, defaults[tool]};
  if(tool==TutorialMark)m.text=keyLabel;
  if(tool==Bubble) m.fontPixels=bubblePixels;
  m.shadow=shadows[tool];
  m.fill=fills[tool];
  m.outline=!noStroke[tool];
  if (tool == Text || tool == Bubble) {
    dragging = false;
    m.rich=textStyle[tool];
    if (!Lettering::edit(this,m,lettering(m))) {
      before = {};
      return;
    }
  }
  if (tool == Pen)
    m.points << down;
  page.marks.append(m);
  selected = page.marks.size() - 1;
  if (tool == Text || tool == Bubble) {
    tool=Move;setCursor(Qt::ArrowCursor);
    commit(before);
    before = {};
  }
  update();
}
void Canvas::mouseMoveEvent(QMouseEvent *e) {
  if(!dragging){
    if(tool!=Move) return;
    setCursor(Qt::ArrowCursor);
    if(!movable(selected) || !frame.contains(e->position())) return;
    auto m=selectionBox(page);
    auto q=m.transform().inverted().map(local(e->position()));
    if(m.cubic() && QLineF(m.secondPoint(),q).length()<8/ratio){setCursor(Qt::OpenHandCursor);return;}
    if(m.hasPoint() && QLineF(m.point(),q).length()<8/ratio){setCursor(Qt::OpenHandCursor);return;}
    if(Mark::rotates(m.type) && QLineF(pivotHandle(m,ratio,page.image.rect()).p2(),q).length()<9/ratio){
      setCursor(Qt::OpenHandCursor);return;
    }
    auto grips=handles(m);
    for(int i=0;i<grips.size();++i)
      if(QLineF(grips[i],q).length()<8/ratio){
        int axis=((i%2?135:45)+m.angle+720+22)/45%4;
        setCursor(grips.size()==2?Qt::CrossCursor:axis==0?Qt::SizeHorCursor:
          axis==1?Qt::SizeFDiagCursor:axis==2?Qt::SizeVerCursor:Qt::SizeBDiagCursor);
        return;
      }
    if(m.bounds().contains(q)) setCursor(Qt::SizeAllCursor);
    return;
  }
  auto q = local(e->position());
  if(selecting){marquee=QRectF(down,q).normalized();update();return;}
  if (tool == Crop){
    if(cropRatio){
      auto delta=q-down;
      double aspect=cropRatio==1?1.:cropRatio==2?16./9:4./3;
      double w=qMin(qAbs(delta.x()),qAbs(delta.y())*aspect);
      q=down+QPointF(delta.x()<0?-w:w,delta.y()<0?-w/aspect:w/aspect);
    }
    crop = QRectF(down, q).normalized();
  }
  else if (tool == Move) {
    auto m = before.marks[selected];
    if (handle < 0) {
      guides.clear();
      auto delta=q-down;
      if(snapping && !m.group && m.type!=Cover && !e->modifiers().testFlag(Qt::AltModifier))
        delta=snap(delta);
      m.shift(delta);
      for(int i:others){
        page.marks[i]=before.marks[i];
        page.marks[i].shift(delta);
      }
      if(m.group) for(int i=0;i<page.marks.size();++i)
        if(i!=selected && before.marks[i].group==m.group){
          page.marks[i]=before.marks[i];
          page.marks[i].shift(q-down);
        }
    }
    else if(multiple()){
      transformSet(q,e->modifiers().testFlag(Qt::ShiftModifier));
      update();return;
    }
    else if(handle==6){
      m.points.clear();m.points<<m.transform().inverted().map(q);
    }
    else if(handle==5){
      m.control=m.transform().inverted().map(q);m.customPoint=true;
    }
    else if(handle==4){
      auto c=m.bounds().center();
      auto delta=QLineF(c,q).angleTo(QLineF(c,down));
      int step=e->modifiers().testFlag(Qt::ShiftModifier)?15:1;
      m.angle=qRound(std::remainder(m.angle+delta,360.)/step)*step;
    }
    else {
      auto tr=m.transform();
      auto pos=tr.inverted().map(q);
      auto points=handles(m);
      auto anchor=points[(handle+points.size()/2)%points.size()];
      if(m.type==Arrow || m.type==StrokeMark || m.type==Lens){
        if(handle==0) m.a=pos; else m.b=pos;
      } else {
        m.resizeTo(QRectF(anchor,pos).normalized());
      }
      m.shift(tr.map(anchor)-m.transform().map(anchor));
    }
    page.marks[selected] = m;
    if(m.type==Step) widthPx=m.width;
  } else {
    auto &m = page.marks[selected];
    m.b = q;
    if (tool == Pen)
      m.points << q;
    if (tool == Step)
      m.a = q;
  }
  update();
}
void Canvas::mouseReleaseEvent(QMouseEvent *e) {
  if (!dragging || e->button() != Qt::LeftButton)
    return;
  mouseMoveEvent(e);
  guides.clear();
  dragging = false;
  if(selecting){
    selecting=false;before={};
    if(marquee.width()>2 && marquee.height()>2){
      for(int i=0;i<page.marks.size();++i){
        auto &m=page.marks.at(i);
        if(m.locked || !m.visible || m.group || !Mark::rotates(m.type))continue;
        auto r=m.extent();
        if(marquee.contains(r.topLeft()) && marquee.contains(r.bottomRight()))others.append(i);
      }
      if(!others.isEmpty()){
        selected=others.takeLast();ink=page.marks.at(selected).color;widthPx=page.marks.at(selected).width;
      }
    }
    marquee={};update();emit picked();return;
  }
  bool valid = tool == Step || QLineF(down, local(e->position())).length() >= 1;
  if(tool==TutorialMark){
    auto &m=page.marks[selected];
    if(!valid || m.bounds().width()<6 || m.bounds().height()<6){
      QSizeF size=m.variant==9?QSizeF(160,40):QSizeF(72,72);
      m.a=down-QPointF(size.width()/2,size.height()/2);
      m.b=m.a+QPointF(size.width(),size.height());
    }
    valid=true;
  }
  if(tool==StrokeMark && !valid){
    auto &m=page.marks[selected];
    m.b=down+(m.variant%16>=9?QPointF(24,104):m.variant%16==8?QPointF(100,32):QPointF(120,0));
    valid=true;
  }
  if (tool == Lens && !valid) {
    page.marks[selected].b = down + QPointF(90, -70);
    valid = true;
  }
  if (tool == Crop) {
    auto r = crop.toAlignedRect().intersected(page.image.rect());
    valid = r.width() > 1 && r.height() > 1;
    if (valid) {
      page.image = page.image.copy(r);
      for (auto &m : page.marks)
        m.shift(-r.topLeft());
      page.marks.removeIf([&](const Mark &m) {
        return !m.extent().adjusted(-1, -1, 1, 1).intersects(page.image.rect());
      });
    }
    use(Move);
  }
  if (tool == Move && handle>=0 && handle!=4) {
    auto m = page.marks[selected];
    valid = valid &&
            (m.type == Arrow || m.type == StrokeMark || m.type == Lens ? QLineF(m.a, m.b).length() >= 1
                                               : !m.bounds().isEmpty());
  }
  if(multiple()) widthPx=page.marks.at(selected).width;
  if (valid)
    commit(before);
  else {
    page = before;
    if (tool != Move)
      selected = -1;
    update();
    emit picked();
  }
  before = {};
}
void Canvas::mouseDoubleClickEvent(QMouseEvent *) {
  if (multiple() || !movable(selected) || tool != Move ||
      (page.marks[selected].type != Text &&
       page.marks[selected].type != Bubble))
    return;
  dragging = false;
  before={};
  editText();
}
QByteArray Canvas::encode(const Page &page) {
  QByteArray data;
  QBuffer buf(&data);
  buf.open(QIODevice::WriteOnly);
  if (!page.image.save(&buf, "PNG"))
    return {};
  QJsonArray rows;
  QHash<qint64,int> pictures;
  bool references=false,teaching=false;
  qint64 encodedBytes=4*((data.size()+2)/3);
  if(encodedBytes>maxProjectBytes)return {};
  for (auto &m : page.marks) {
    QJsonArray pts;
    for (auto q : m.points)
      pts.append(QJsonArray{q.x(), q.y()});
    QJsonValue asset(QStringLiteral(""));
    if (m.type == Picture) {
      const auto key=m.asset.cacheKey();
      if(pictures.contains(key)){
        asset=pictures.value(key);
        references=true;
      } else {
        QByteArray png;
        QBuffer b(&png);
        b.open(QIODevice::WriteOnly);
        if (!m.asset.save(&b, "PNG"))return {};
        encodedBytes+=4*((png.size()+2)/3);
        if(encodedBytes>maxProjectBytes)return {};
        pictures.insert(key,rows.size());
        asset=QString::fromLatin1(png.toBase64());
      }
    }
    // Keep the original picture ID on disk, including in mixed projects.
    teaching|=m.type==TutorialMark || m.type==StrokeMark;
    int id=m.type==Picture?15:m.type==TutorialMark?16:m.type==StrokeMark?17:m.type;
    rows.append(QJsonArray{id, m.a.x(), m.a.y(), m.b.x(), m.b.y(),
                           m.color.name(), m.width, m.text, pts, m.variant,
                           asset,m.visible,m.locked,
                           m.opacity,m.group,m.name,
                           m.fill.isValid()?m.fill.name(QColor::HexArgb):QString(),m.outline,
                           m.angle,m.boxSize.width(),m.boxSize.height(),m.fontPixels,
                           m.styleData(),m.customPoint,m.control.x(),m.control.y()});
  }
  auto bytes=QJsonDocument(
             QJsonObject{{"version", teaching?7:references?6:5},{"orderedLayers",true},{"margin",page.margin},{"start",page.start.name()},{"end",page.end.name()},
                         {"first", page.first},
                         {"letters", page.letters},
                         {"brightness", page.brightness},
                         {"contrast", page.contrast},
                         {"saturation", page.saturation},
                         {"png", QString::fromLatin1(data.toBase64())},
                         {"marks", rows}})
      .toJson(QJsonDocument::Compact);
  return bytes.size()<=maxProjectBytes ? bytes : QByteArray{};
}
QByteArray Canvas::flattenedProject() const {
  if(inGesture() || page.image.isNull())return {};
  // Build a fresh page from rendered pixels. Never serialize the source,
  // annotation payloads, OCR text, metadata or the editor history.
  auto image=renderImage();
  if(image.isNull())return {};
  return encode(Page{image,{}});
}
static bool decodeProjectImage(const QJsonValue &value,QByteArray &bytes){
  if(!value.isString())return false;
  bytes=QByteArray::fromBase64(value.toString().toLatin1(),QByteArray::AbortOnBase64DecodingErrors);
  // Some PNG decoders accept a truncated stream after the last scanline.
  static const QByteArray end=QByteArray::fromHex("0000000049454e44ae426082");
  return bytes.endsWith(end);
}
bool Canvas::restore(const QByteArray &data) {
  if(data.size()>maxRecoveryBytes)return false;
  auto root = QJsonDocument::fromJson(data).object();
  QHash<QByteArray,QImage> decoded;
  int version = root["version"].toInt();
  if ((version < 1 || version > 7) || !root["marks"].isArray())
    return false;
  Page p;
  if(version>=3){
    p.margin=qBound(0,root["margin"].toInt(),300);
    p.start=QColor(root["start"].toString());
    p.end=QColor(root["end"].toString());
    if(!p.start.isValid() || !p.end.isValid()) return false;
  }
  if (version >= 2) {
    p.first = qBound(1, root["first"].toInt(1), 999);
    p.letters = root["letters"].toBool();
    p.brightness = qBound(-100, root["brightness"].toInt(), 100);
    p.contrast = qBound(-100, root["contrast"].toInt(), 100);
    p.saturation = qBound(-100, root["saturation"].toInt(), 100);
  }
  {
    QByteArray png;
    if(!decodeProjectImage(root["png"],png) || !p.image.loadFromData(png,"PNG"))return false;
  }
  for (auto row : root["marks"].toArray()) {
    auto r = row.toArray();
    if (r.size() != (version == 1 ? 9 : version==2 ? 11 : version==3?16:version==4?22:26) || !r[8].isArray())
      return false;
    for(int i=1;i<=4;++i)if(!r[i].isDouble())return false;
    int id=r[0].toInt(-1);
    if(id>(version>=7?17:15))return false;
    Mark m{id==15?Picture:id==16?TutorialMark:id==17?StrokeMark:id,
           {r[1].toDouble(), r[2].toDouble()},
           {r[3].toDouble(), r[4].toDouble()},
           QColor(r[5].toString()),
           r[6].toInt(),
           r[7].toString(),
           {}};
    if (version >= 2) {
      m.variant = qBound(0, r[9].toInt(), m.type==TutorialMark?9:m.type==StrokeMark?396:m.type==Arrow?7:m.type==Bubble?4:3);
      if(version>=3){
        m.visible=m.type==Cover || r[11].toBool(true);
        m.locked=r[12].toBool();
        m.opacity=(m.type==Cover || m.type==Focus)?100:qBound(0,r[13].toInt(100),100);
        m.group=m.type==Cover?0:qBound(0,r[14].toInt(),10000000);
        m.name=r[15].toString().left(64);
      }
      if (m.type == Picture) {
        if(version>=6 && r[10].isDouble()){
          int index=r[10].toInt(-1);
          if(index<0 || index>=p.marks.size() || p.marks.at(index).type!=Picture)return false;
          m.asset=p.marks.at(index).asset;
        } else {
          QByteArray png;
          if(!decodeProjectImage(r[10],png))return false;
          auto hash=QCryptographicHash::hash(png,QCryptographicHash::Sha256);
          if(decoded.contains(hash))m.asset=decoded.value(hash);
          else {
            if(!m.asset.loadFromData(png,"PNG"))return false;
            decoded.insert(hash,m.asset);
          }
        }
      }
    }
    if (m.type < Arrow || m.type > (version == 1 ? Cover : Picture) ||
        m.width < 1 || m.width > 36 || !m.color.isValid())
      return false;
    if(m.type==StrokeMark && (m.variant%16>12 || (m.variant>=16 && m.variant%16>2)))return false;
    if(m.type==TutorialMark)m.text=m.text.left(64);
    if(version>=4){
      if(Mark::shape(m.type)){
        m.fill=QColor(r[16].toString());
        m.outline=r[17].toBool(true) || !m.fill.isValid() || !m.fill.alpha();
      }
      if(Mark::rotates(m.type)) m.angle=qBound(-360,r[18].toInt(),360);
      if(m.type==Bubble) m.fontPixels=qBound(0,r[21].toInt(),180);
      if(m.type==Text || m.type==Bubble)
        m.boxSize=QSizeF(r[19].toDouble(),r[20].toDouble());
    } else if(m.type==Bubble){m.fill=m.color;m.outline=false;}
    if(version>=5){
      if(!r[22].isObject())return false;
      Mark style{};
      style.type=m.type;style.readStyle(r[22].toObject());
      m.shadow=style.shadow;m.rich=style.rich;
      m.customPoint=r[23].toBool();
      m.control={r[24].toDouble(),r[25].toDouble()};
    }
    for (auto pair : r[8].toArray()) {
      auto a = pair.toArray();
      if (a.size() != 2 || !a[0].isDouble() || !a[1].isDouble())
        return false;
      m.points << QPointF(a[0].toDouble(), a[1].toDouble());
    }
    p.marks << m;
  }
  // Original renderers always drew pictures and filters below annotations.
  // Import that visible order once so opening a legacy project cannot hide notes.
  if(version<=5 && !root.value("orderedLayers").toBool()){
    auto rank=[](int type){
      if(type==Picture || type==Blur || type==Mosaic)return 0;
      if(type==Focus)return 1;
      return 2;
    };
    std::stable_sort(p.marks.begin(),p.marks.end(),[&](const Mark &a,const Mark &b){
      return rank(a.type)<rank(b.type);
    });
  }
  load(p);
  return true;
}

void Canvas::toggleSelection(int i){
  if(dragging || !movable(i)) return;
  auto eligible=[&](int id){
    auto &m=page.marks.at(id);
    return movable(id) && !m.group && Mark::rotates(m.type);
  };
  if(selected<0){select(i);return;}
  if(!eligible(i) || !eligible(selected)) return;
  if(i==selected){
    if(others.isEmpty()){use(Move);return;}
    selected=others.takeLast();
    ink=page.marks.at(selected).color;
    widthPx=page.marks.at(selected).width;
  } else if(!others.removeOne(i)) others.append(i);
  update();emit picked();
}

Mark Canvas::selectionBox(const Page &doc) const {
  if(!multiple()) return doc.marks.at(selected);
  auto r=doc.marks.at(selected).extent();
  for(int id:others){
    auto e=doc.marks.at(id).extent();
    r=QRectF(QPointF(qMin(r.left(),e.left()),qMin(r.top(),e.top())),
             QPointF(qMax(r.right(),e.right()),qMax(r.bottom(),e.bottom())));
  }
  return {Box,r.topLeft(),r.bottomRight(),Qt::white,1};
}

void Canvas::transformSet(QPointF q,bool precise){
  auto box=selectionBox(before);
  auto pivot=box.bounds().center();
  double scale=1;
  int degrees=0;
  if(handle==4){
    int step=precise?15:1;
    degrees=qRound(std::remainder(QLineF(pivot,q).angleTo(QLineF(pivot,down)),360.)/step)*step;
  } else {
    pivot=handles(box).at((handle+2)%4);
    auto v=down-pivot;
    scale=qBound(.05,QPointF::dotProduct(q-pivot,v)/qMax(1.,QPointF::dotProduct(v,v)),20.);
  }
  QTransform tr;
  tr.translate(pivot.x(),pivot.y()).rotate(degrees).scale(scale,scale).translate(-pivot.x(),-pivot.y());
  for(int id:selection()){
    auto m=before.marks.at(id);
    auto center=tr.map(m.bounds().center());
    if(scale!=1){
      m.a*=scale;m.b*=scale;
      if(m.customPoint)m.control*=scale;
      for(int j=0;j<m.rich.size();++j){
        auto run=m.rich.at(j).toArray();
        if(run.size()==8){run[3]=qBound(6,qRound(run[3].toInt()*scale),240);m.rich[j]=run;}
      }
      for(auto &pt:m.points) pt*=scale;
      if(!m.boxSize.isEmpty()) m.boxSize*=scale;
      m.width=qBound(1,qRound(m.width*scale),36);
      if(m.fontPixels) m.fontPixels=qBound(6,qRound(m.fontPixels*scale),180);
    }
    m.angle=int(std::remainder(double(m.angle+degrees),360.));
    m.shift(center-m.bounds().center());
    page.marks[id]=m;
  }
}

QPointF Canvas::snap(QPointF delta){
  if(QLineF({},delta).length()<1) return delta;
  auto rect=selectionBox(before).extent().translated(delta);
  QPointF correction;
  double best[2]={5/ratio,5/ratio}, target[2]={};
  auto check=[&](QRectF other){
    for(int axis=0;axis<2;++axis){
      auto positions=[axis](QRectF r)->std::array<double,3>{
        if(axis) return {r.top(),r.center().y(),r.bottom()};
        return {r.left(),r.center().x(),r.right()};
      };
      for(double p:positions(rect)) for(double t:positions(other)){
        if(qAbs(t-p)>=best[axis]) continue;
        best[axis]=qAbs(t-p);
        target[axis]=t;
        if(axis) correction.setY(t-p);else correction.setX(t-p);
      }
    }
  };
  check(page.image.rect());
  for(int i=0;i<before.marks.size();++i){
    auto &m=before.marks.at(i);
    if(i!=selected && !others.contains(i) && m.visible && m.type!=Cover) check(m.extent());
  }
  if(best[0]<5/ratio) guides<<QLineF(target[0],0,target[0],page.image.height());
  if(best[1]<5/ratio) guides<<QLineF(0,target[1],page.image.width(),target[1]);
  return delta+correction;
}

void Canvas::applyPreset(const Mark &s){
  int t=selected<0?tool:page.marks.at(selected).type;
  if(dragging || multiple() || t!=s.type || t<Arrow || t>Picture || t==Cover ||
     (selected>=0 && !movable(selected)) || !s.color.isValid()) return;
  ink=s.color; widthPx=qBound(1,s.width,36);
  defaults[t]=s.variant;
  fills[t]=s.fill;
  noStroke[t]=!s.outline && s.fill.isValid() && s.fill.alpha();
  shadows[t]=s.shadow;
  textStyle[t]=s.rich;
  if(t==Bubble) bubblePixels=qBound(6,s.fontPixels,180);
  if(selected<0){emit picked();return;}
  auto old=page;
  auto &m=page.marks[selected];
  m.color=ink;m.width=widthPx;m.variant=s.variant;
  m.fill=s.fill;m.outline=!noStroke[t];
  m.shadow=s.shadow;
  if(s.rich.isEmpty() && (t==Bubble || t==Text))m.rich={};
  if(!s.rich.isEmpty()){
    m.rich=s.rich;
    auto run=m.rich.at(0).toArray();
    if(run.size()==8){run[0]=0;run[1]=int(m.text.size());m.rich=QJsonArray{QJsonValue(run)};}
    if(m.boxSize.isEmpty())m.resizeTo(m.bounds());
  }
  if(t==Bubble) m.fontPixels=bubblePixels;
  commit(old);
}

void Canvas::applyDocument(const QImage &image){
  if(dragging || image.isNull() || page.image.isNull())return;
  Page old=page;
  page=Page{image,{}};
  cache={};key=0;
  zoom=0;
  use(Move);
  updateViewSize();
  commit(std::move(old));
}
