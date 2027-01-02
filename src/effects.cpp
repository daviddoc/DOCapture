#include "canvas.h"
#include <cmath>
#include <utility>

QString Page::label(int index) const {
  int n = first + index;
  if (!letters)
    return QString::number(n);
  QString out;
  while (n > 0) {
    --n;
    out.prepend(QChar('A' + n % 26));
    n /= 26;
  }
  return out;
}
void Canvas::variant(int t, int value) {
  defaults[t] = value;
  if (!movable(selected) || page.marks[selected].type != t ||
      page.marks[selected].variant == value)
    return;
  auto old = page;
  page.marks[selected].variant = value;
  if(t==Bubble || t==Arrow)page.marks[selected].customPoint=false;
  if(t==Arrow)page.marks[selected].points.clear();
  if((t==Box || t==Picture) && (value&2))page.marks[selected].shadow.enabled=false;
  commit(old);
}
void Canvas::numbering(int first, bool letters) {
  if (page.first == first && page.letters == letters)
    return;
  auto old = page;
  page.first = qBound(1, first, 999);
  page.letters = letters;
  commit(old);
}
void Canvas::colors(int b, int c, int s) {
  if (page.image.isNull() ||
      (page.brightness == b && page.contrast == c && page.saturation == s))
    return;
  auto old = page;
  page.brightness = b;
  page.contrast = c;
  page.saturation = s;
  commit(old);
}
void Canvas::duplicate() {
  if (!movable(selected) || dragging)
    return;
  auto old = page;
  auto ids=selection();
  std::sort(ids.begin(),ids.end());
  others.clear();
  for(int id:ids){
    auto m=old.marks.at(id);
    m.group=0;
    m.shift({16,16});
    page.marks.append(m);
    others<<page.marks.size()-1;
  }
  selected=others.takeLast();
  commit(old);
}
void Canvas::reorder(int delta) {
  int i = selected + delta;
  if (multiple() || dragging || !movable(selected) || i < 0 || i >= page.marks.size())
    return;
  auto old = page;
  page.marks.move(selected, i);
  selected = i;
  commit(old);
}
bool Canvas::insertImage(QImage im, int layout, int gap) {
  if (im.isNull() || dragging || gap < 0 || gap > 500)
    return false;
  im.setDevicePixelRatio(1);
  if (page.image.isNull()) {
    load({im, {}});
    return true;
  }
  auto old = page;
  auto s = page.image.size();
  QPointF pos;
  QSize size = im.size();
  if (layout == 0) {
    if (size.width() > s.width() || size.height() > s.height())
      size.scale(s, Qt::KeepAspectRatio);
    pos = QPointF((s.width() - size.width()) / 2.,
                  (s.height() - size.height()) / 2.);
  } else {
    if (layout == 1) {
      pos = QPointF(s.width() + gap, 0);
      s = QSize(s.width() + gap + size.width(),
                qMax(s.height(), size.height()));
    } else {
      pos = QPointF(0, s.height() + gap);
      s = QSize(qMax(s.width(), size.width()),
                s.height() + gap + size.height());
    }
    if (qint64(s.width()) * s.height() > 32000000)
      return false;
    QImage expanded(s, QImage::Format_ARGB32_Premultiplied);
    if (expanded.isNull())
      return false;
    expanded.fill(Qt::transparent);
    QPainter p(&expanded);
    p.drawImage(0, 0, page.image);
    p.end();
    page.image = expanded;
  }
  Mark pic{Picture,
           pos,
           pos + QPointF(size.width(), size.height()),
           ink,
           widthPx,
           {},
           {},
           defaults[Picture],
           im};
  page.marks.append(pic);
  select(page.marks.size() - 1);
  commit(old);
  return true;
}
const QImage &Canvas::adjusted() const {
  if (!(page.brightness || page.contrast || page.saturation))
    return page.image;
  std::array<int, 3> params = {page.brightness, page.contrast, page.saturation};
  if (key == page.image.cacheKey() && settings == params && !cache.isNull())
    return cache;
  cache=applyAdjustments(page);
  settings=params;
  key=page.image.cacheKey();
  return cache.isNull()?page.image:cache;
}
QImage Canvas::applyAdjustments(const Page &page){
  if(!(page.brightness || page.contrast || page.saturation))return page.image;
  auto cache=page.image.convertToFormat(QImage::Format_ARGB32);
  if (cache.isNull())
    return page.image;
  const double contrast = 1 + page.contrast / 100.,
               saturation = 1 + page.saturation / 100.;
  for (int y = 0; y < cache.height(); ++y) {
    auto row = reinterpret_cast<QRgb *>(cache.scanLine(y));
    for (int x = 0; x < cache.width(); ++x) {
      QRgb v = row[x];
      double l = .2126 * qRed(v) + .7152 * qGreen(v) + .0722 * qBlue(v);
      auto channel = [&](int ch) {
        return qBound(0,
                      qRound((l + saturation * (ch - l) - 127.5) * contrast +
                             127.5 + page.brightness * 2.55),
                      255);
      };
      row[x] = qRgba(channel(qRed(v)), channel(qGreen(v)), channel(qBlue(v)),
                     qAlpha(v));
    }
  }
  return cache;
}
static void soften(QImage &im, int rad) {
  // Two separable box passes, with a sliding window in each direction.
  im = im.convertToFormat(QImage::Format_ARGB32_Premultiplied);
  if (im.isNull())
    return;
  for (int pass = 0; pass < 4; ++pass) {
    const bool vertical = pass % 2;
    int len = vertical ? im.height() : im.width(),
        rows = vertical ? im.width() : im.height();
    QVector<QRgb> temp(len);
    int div = 2 * rad + 1;
    auto data = reinterpret_cast<QRgb *>(im.bits());
    int stride = im.bytesPerLine() / 4;
    for (int y = 0; y < rows; y++) {
      auto base = data + (vertical ? y : y * stride);
      int step = vertical ? stride : 1;
      int a = 0, r = 0, g = 0, b = 0;
      auto add = [&](int i, int sign) {
        QRgb v = base[qBound(0, i, len - 1) * step];
        a += sign * qAlpha(v);
        r += sign * qRed(v);
        g += sign * qGreen(v);
        b += sign * qBlue(v);
      };
      for (int i = -rad; i <= rad; ++i)
        add(i, 1);
      for (int i = 0; i < len; i++) {
        temp[i] = qRgba(r / div, g / div, b / div, a / div);
        add(i - rad, -1);
        add(i + rad + 1, 1);
      }
      for (int i = 0; i < len; ++i)
        base[i * step] = temp[i];
    }
  }
}
QImage Canvas::compositeOf(const Page &page,const QImage &adjustedImage){
  QImage result=adjustedImage.convertToFormat(QImage::Format_ARGB32_Premultiplied);
  if(result.isNull() || page.marks.isEmpty())return result;
  // Later pictures can reintroduce content below a cover. Mask each
  // sampled patch before a filter can spread it past the edges.
  QList<QRect> covers;
  for(const auto &m:page.marks)
    if(m.type==Cover)covers.append(m.bounds().toAlignedRect());
  auto protect=[&](QImage &image,QPoint origin){
    if(covers.isEmpty() || image.isNull())return;
    QPainter mask(&image);
    for(const auto &area:std::as_const(covers))mask.fillRect(area.translated(-origin),Qt::black);
  };
  QPainterPath holes;
  holes.setFillRule(Qt::WindingFill);
  const Mark *lastFocus=nullptr;
  for(const auto &m:page.marks)if(m.type==Focus && m.visible && m.opacity){
    QPainterPath hole;
    if(m.variant==1)hole.addEllipse(m.bounds());
    else hole.addRoundedRect(m.bounds(),12,12);
    holes.addPath(m.transform().map(hole));
    lastFocus=&m;
  }
  int n=0;
  for(const auto &m:page.marks){
    if(!m.visible || !m.opacity || m.type==Cover)continue;
    if(m.type==Focus){
      if(&m==lastFocus){
        QPainterPath full;
        full.addRect(result.rect());
        QPainter p(&result);
        p.fillPath(full.subtracted(holes),QColor(3,8,19,155));
      }
      continue;
    }
    if(m.type!=Picture && m.type!=Blur && m.type!=Mosaic){
      QImage source;
      if(m.type==Lens){
        // Avoid detaching the full image for each lens.
        const QRect sample=m.lensSource().toAlignedRect();
        source=result.copy(sample);
        protect(source,sample.topLeft());
      }
      QPainter painter(&result);
      painter.setRenderHint(QPainter::Antialiasing);
      paintAnnotation(painter,m,n,source,page);
      if(m.type==Step)++n;
      continue;
    }
    auto r = m.bounds();
    auto clip = m.extent().toAlignedRect().intersected(result.rect());
    if (clip.isEmpty())
      continue;
    if (m.type == Picture) {
      QPainter p(&result);
      if(m.shadow.enabled)m.shadow.paint(p,m.extent(),result.size(),[&](QPainter &mask){
        mask.setTransform(m.transform(),true);
        mask.setOpacity(m.opacity/100.);
        mask.drawImage(r,m.asset);
      });
      p.setOpacity(m.opacity/100.);
      p.setRenderHints(QPainter::Antialiasing |
                       QPainter::SmoothPixmapTransform);
      p.setTransform(m.transform());
      qreal radius = (m.variant & 1) ? 3 * m.width : 0;
      if (m.variant & 2) {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, 14));
        for (int i = 1; i <= 10; i++)
          p.drawRoundedRect(r.adjusted(-i, 6 - i, i, 6 + i), radius + i,
                            radius + i);
      }
      QPainterPath mask;
      mask.addRoundedRect(r, radius, radius);
      p.setClipPath(mask);
      p.drawImage(r, m.asset);
      continue;
    }
    auto patch = result.copy(clip);
    protect(patch,clip.topLeft());
    if (m.type == Blur)
      soften(patch, m.width);
    else
      patch = patch.scaled(qMax(1, clip.width() / (2 * m.width)),
                           qMax(1, clip.height() / (2 * m.width)),
                           Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    QPainter p(&result);
    p.setOpacity(m.opacity/100.);
    if(m.opacity==100) p.setCompositionMode(QPainter::CompositionMode_Source);
    if(m.angle || m.variant==1){
      QPainterPath mask;
      if(m.variant==1) mask.addEllipse(r); else mask.addRect(r);
      p.setClipPath(m.transform().map(mask));
    }
    p.drawImage(clip, patch);
  }
  protect(result,{});
  return result;
}

bool Canvas::layer(int i, bool visible, bool locked, int opacity, QString name) {
  if (dragging || i<0 || i>=page.marks.size()) return false;
  auto old=page;
  auto &m=page.marks[i];
  name=name.trimmed().left(64);
  if (m.type==Cover) { visible=true; opacity=100; }
  if (m.type==Focus) opacity=100;
  opacity=qBound(0,opacity,100);
  if(m.locked==locked && m.visible==visible && m.opacity==opacity && m.name==name)
    return false;
  if(locked || !visible) others.clear();
  m.locked=locked;
  m.visible=visible;
  m.opacity=opacity;
  m.name=name;
  commit(old);
  return true;
}

bool Canvas::movable(int i) const {
  if(i<0 || i>=page.marks.size()) return false;
  const auto &m=page.marks[i];
  if(m.locked || !m.visible) return false;
  if(m.group)
    for(const auto &other:page.marks)
      if(other.group==m.group && other.locked) return false;
  return true;
}

bool Canvas::arrange(QList<int> ids,int op) {
  if(dragging || op<0 || op>9 || ids.size()<(op==9?1:op==6||op==7?3:2)) return false;
  QSet<int> seen;
  for(int i:ids) {
    if(i<0 || i>=page.marks.size() || seen.contains(i)) return false;
    const auto &m=page.marks[i];
    if(m.locked || m.type==Cover || (op<9 && (!m.visible || m.group))) return false;
    seen.insert(i);
  }
  Page old=page;
  if(op==8) {
    int id=1;
    for(const auto &m:old.marks) id=qMax(id,m.group+1);
    for(int i:ids) page.marks[i].group=id;
    others.clear();
  } else if(op==9) {
    QSet<int> groups;
    for(int i:ids) if(old.marks[i].group) groups.insert(old.marks[i].group);
    if(groups.isEmpty()) return false;
    for(const auto &m:old.marks) if(groups.contains(m.group)&&m.locked) return false;
    for(auto &m:page.marks) if(groups.contains(m.group)) m.group=0;
  } else {
    bool horizontal=op<3 || op==6;
    auto start=[&](int i){auto r=old.marks[i].extent();return horizontal?r.left():r.top();};
    auto length=[&](int i){auto r=old.marks[i].extent();return horizontal?r.width():r.height();};
    std::stable_sort(ids.begin(),ids.end(),[&](int a,int b){return start(a)<start(b);});
    double low=start(ids.first()),high=low,total=0;
    for(int i:ids) { high=qMax(high,start(i)+length(i)); total+=length(i); }
    double gap=op>=6?(high-low-total)/(ids.size()-1):0, next=low;
    if(op>=6 && gap<0) return false;
    for(int i:ids) {
      double target=op>=6?next:low+(high-low-length(i))*(op%3)*.5;
      double delta=target-start(i);
      page.marks[i].shift(horizontal?QPointF(delta,0):QPointF(0,delta));
      next+=length(i)+gap;
    }
  }
  commit(old);
  return true;
}

void Canvas::backdrop(int margin, QColor start, QColor end) {
  if(dragging || page.image.isNull() || !start.isValid() || !end.isValid()
     || margin<0 || margin>300) return;
  auto old=page;
  page.margin=margin;
  page.start=start;
  page.end=end;
  commit(old);
}

void Canvas::paintBackdrop(QPainter &p) const { drawBackdrop(p,page); }
void Canvas::drawBackdrop(QPainter &p,const Page &page){
  int k=page.margin;
  if(!k) return;
  QRectF r=QRectF(page.image.rect()).adjusted(-k,-k,k,k);
  QLinearGradient g(r.topLeft(),r.bottomRight());
  g.setColorAt(0,page.start);
  g.setColorAt(1,page.end);
  p.fillRect(r,g);
}

void Shadow::paint(QPainter &out,QRectF bounds,QSize size,const std::function<void(QPainter&)> &draw) const {
  if(!enabled || !color.alpha())return;
  int pad=blur*2+2;
  QRect area=bounds.adjusted(-pad,-pad,pad,pad).intersected(
    QRectF(QPointF(),size).translated(-offset).adjusted(-pad,-pad,pad,pad)).toAlignedRect();
  if(area.isEmpty() || qint64(area.width())*area.height()>64000000)return;
  QImage mask(area.size(),QImage::Format_ARGB32_Premultiplied);
  if(mask.isNull())return;
  mask.fill(Qt::transparent);
  QPainter p(&mask);
  p.setRenderHint(QPainter::Antialiasing);
  p.translate(-area.topLeft());draw(p);
  p.resetTransform();p.setCompositionMode(QPainter::CompositionMode_SourceIn);
  p.fillRect(mask.rect(),color);p.end();
  if(blur)soften(mask,blur);
  out.drawImage(area.topLeft()+offset,mask);
}

void Canvas::changeShadow(Shadow value){
  if(dragging || multiple())return;
  int t=selected<0?tool:page.marks.at(selected).type;
  if(!Mark::canShadow(t) || (selected>=0 && !movable(selected)))return;
  shadows[t]=value;
  if(t==Box || t==Picture)defaults[t]&=1;
  if(selected<0){emit picked();return;}
  auto old=page;
  auto &m=page.marks[selected];
  if(t==Box || t==Picture)m.variant&=1;
  m.shadow=value;commit(old);
}
void Canvas::resetPoint(){
  if(!movable(selected)||multiple()||dragging)return;
  auto old=page;
  page.marks[selected].customPoint=false;
  if(page.marks[selected].type==Arrow)page.marks[selected].points.clear();
  commit(old);
}
QJsonObject Mark::styleData() const {
  return {{"color",color.name()},{"width",width},{"variant",variant},
    {"fill",fill.isValid()?fill.name(QColor::HexArgb):QString()},{"outline",outline},{"pixels",fontPixels},
    {"shadow",shadow.enabled},{"dx",shadow.offset.x()},{"dy",shadow.offset.y()},
    {"blur",shadow.blur},{"shade",shadow.color.name(QColor::HexArgb)},{"rich",rich}};
}
void Mark::readStyle(const QJsonObject &o){
  color=QColor(o["color"].toString());width=qBound(1,o["width"].toInt(),36);
  variant=qBound(0,o["variant"].toInt(),type==TutorialMark?9:type==StrokeMark?396:type==Arrow?7:type==Bubble?4:3);
  fill=QColor(o["fill"].toString());outline=o["outline"].toBool(true)||!fill.isValid()||!fill.alpha();
  fontPixels=qBound(0,o["pixels"].toInt(),180);
  shadow.enabled=canShadow(type)&&o["shadow"].toBool();
  shadow.offset={qBound(-100,o["dx"].toInt(),100),qBound(-100,o["dy"].toInt(),100)};
  shadow.blur=qBound(0,o["blur"].toInt(),32);
  QColor shade(o["shade"].toString());if(shade.isValid())shadow.color=shade;
  if(type==Text || type==Bubble)rich=o["rich"].toArray();
}

void Canvas::changeKeys(QString keys){
  keys=keys.simplified().left(64);
  if(keys.isEmpty() || dragging)return;
  keyLabel=keys;
  if(!movable(selected) || page.marks.at(selected).type!=TutorialMark ||
     page.marks.at(selected).text==keys)return;
  auto old=page;
  page.marks[selected].text=keys;
  commit(old);
}
