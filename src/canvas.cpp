#include "canvas.h"
#include <cmath>

static QFont fontFor(int w) {
  QFont f;
  f.setPixelSize(w * 5);
  f.setBold(true);
  return f;
}
QRectF Mark::bounds() const {
  if (type == Bubble)
    return QFontMetricsF(fontFor(width))
        .boundingRect(text)
        .translated(a)
        .adjusted(-12, -9, 12, 9);
  if (type == Text)
    return QFontMetricsF(fontFor(width)).boundingRect(text).translated(a);
  if (type == Step)
    return QRectF(a - QPointF(width * 4, width * 4),
                  QSizeF(width * 8, width * 8));
  if (type == Pen)
    return points.boundingRect();
  return QRectF(a, b).normalized();
}
void Mark::shift(QPointF d) {
  a += d;
  b += d;
  points.translate(d);
}
Canvas::Canvas() {
  setMinimumSize(250, 180);
  setFocusPolicy(Qt::StrongFocus);
}
void Canvas::load(Page p) {
  page = p;
  page.image.setDevicePixelRatio(1);
  past.clear();
  future.clear();
  zoom = 1;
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
  tool = t;
  selected = -1;
  crop = {};
  setCursor(t == Move ? Qt::ArrowCursor : Qt::CrossCursor);
  update();
  emit picked();
}
void Canvas::select(int i) {
  use(Move);
  if (i >= 0 && i < page.marks.size()) {
    selected = i;
    ink = page.marks[i].color;
    widthPx = page.marks[i].width;
  }
  update();
  emit picked();
}
void Canvas::adjust(double f) {
  zoom = f == 0 ? 1 : qBound(.2, zoom * f, 5.);
  setMinimumSize(250, 180);
  if (zoom > 1 && !page.image.isNull()) {
    auto s = page.image.size().scaled(parentWidget()->size() - QSize(48, 48),
                                      Qt::KeepAspectRatio);
    setMinimumSize(s * zoom);
  }
  update();
}
void Canvas::commit(Page old) {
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
  page.marks.removeAt(selected);
  selected = -1;
  commit(old);
}
static QList<QPointF> handles(const Mark &m) {
  if (m.type == Arrow || m.type == Lens)
    return {m.a, m.b};
  if (m.type == Box || m.type == Oval || m.type == Cover || m.type == Mosaic ||
      m.type == Blur || m.type == Focus || m.type == Picture ||
      m.type == Highlight) {
    auto r = m.bounds();
    return {r.topLeft(), r.topRight(), r.bottomRight(), r.bottomLeft()};
  }
  return {};
}
void Canvas::paintContent(QPainter &p, bool guide) const {
  auto bg = ground();
  p.drawImage(0, 0, bg);
  p.setRenderHint(QPainter::Antialiasing);
  int n = 0;
  for (auto &m : page.marks) {
    if(!m.visible || !m.opacity) continue;
    p.save();
    p.setOpacity(m.opacity/100.);
    p.setPen(
        QPen(m.color, m.width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    auto r = m.bounds();
    switch (m.type) {
    case Arrow: {
      if (m.variant == 2) {
        auto pen = p.pen();
        pen.setStyle(Qt::DashLine);
        p.setPen(pen);
      }
      QPointF tangent=m.a;
      if(m.variant==4 || m.variant==5){
        QPainterPath path(m.a);
        auto d=m.b-m.a;
        if(m.variant==4){
          tangent=(m.a+m.b)*.5+QPointF(-d.y(),d.x())*.35;
          path.quadTo(tangent,m.b);
        } else {
          tangent={m.a.x()+d.x()*.5,m.b.y()};
          path.lineTo(tangent.x(),m.a.y());
          path.lineTo(tangent);
          if(qFuzzyIsNull(d.x())) tangent=m.a;
          path.lineTo(m.b);
        }
        p.drawPath(path);
      } else p.drawLine(m.a, m.b);
      p.setPen(QPen(m.color, m.width, Qt::SolidLine, Qt::RoundCap));
      if (m.variant == 3)
        break;
      auto head = [&](QPointF end, QPointF start) {
        QLineF ln(end, start);
        auto angle = ln.angle();
        ln.setLength(qMin(4. * m.width, ln.length() * .6));
        for (auto off : {-28, 28}) {
          ln.setAngle(angle + off);
          p.drawLine(ln);
        }
      };
      head(m.b, tangent);
      if (m.variant == 1)
        head(m.a, m.b);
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
      auto label = page.label(n++);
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
    case Bubble: {
      p.setPen(Qt::NoPen);
      p.setBrush(m.color);
      p.drawRoundedRect(r, 10, 10);
      p.drawPolygon(QPolygonF{{r.left() + 10, r.bottom() - 1},
                              {r.left() + 26, r.bottom() - 1},
                              {r.left() + 9, r.bottom() + 14}});
      p.setFont(fontFor(m.width));
      p.setPen(m.color.lightness() > 130 ? Qt::black : Qt::white);
      p.drawText(m.a, m.text);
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
      p.drawImage(
          dest, bg,
          QRectF(m.a.x() - small, m.a.y() - small, small * 2, small * 2));
      p.restore();
      p.drawEllipse(dest);
      break;
    }

    case Text:
      p.setFont(fontFor(m.width));
      p.drawText(m.a, m.text);
      break;
    }
    p.restore();
  }
  for (const auto &m : page.marks)
    if (m.type == Cover)
      p.fillRect(m.bounds().toAlignedRect(), Qt::black);
  if (guide && movable(selected)) {
    p.setPen(QPen(Qt::white, 1 / ratio, Qt::DashLine));
    p.drawRect(page.marks[selected].bounds().adjusted(-6, -6, 6, 6));
    if (tool == Move) {
      p.setPen(QPen(QColor("#162029"), 1 / ratio));
      p.setBrush(QColor("#60a5fa"));
      for (auto point : handles(page.marks[selected]))
        p.drawEllipse(point, 5 / ratio, 5 / ratio);
    }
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
  p.fillRect(rect(), QColor("#11161e"));
  p.setPen(QColor("#303742"));
  for (int y = 8; y < height(); y += 20)
    for (int i = 8; i < width(); i += 20)
      p.drawPoint(i, y);
  if (page.image.isNull()) {
    p.setPen(QColor("#d0dce5"));
    p.setFont(fontFor(4));
    p.drawText(rect(), Qt::AlignCenter,
               "Captura la pantalla o abre una imagen");
    return;
  }
  QSizeF size = page.image.size()+QSize(2*page.margin,2*page.margin);
  size.scale(QSizeF(width() - 30, height() - 30), Qt::KeepAspectRatio);
  size *= qMin(1., zoom);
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
void Canvas::mousePressEvent(QMouseEvent *e) {
  if (page.image.isNull() || !frame.contains(e->position()) ||
      e->button() != Qt::LeftButton || dragging)
    return;
  down = local(e->position());
  handle = -1;
  if (tool == Move && movable(selected)) {
    auto points = handles(page.marks[selected]);
    for (int i = 0; i < points.size(); ++i)
      if (QLineF(points[i], down).length() < 8 / ratio) {
        handle = i;
        dragging = true;
        before = page;
        return;
      }
  }
  selected = -1;
  if (tool == Move) {
    double k = 7 / ratio;
    for (int i = page.marks.size() - 1; i >= 0; --i) {
      if (!movable(i)) continue;
      if (page.marks[i].type == Lens
              ? QLineF(page.marks[i].b, down).length() <
                        12 * page.marks[i].width ||
                    QLineF(page.marks[i].a, down).length() <
                        6 * page.marks[i].width
              : page.marks[i].bounds().adjusted(-k, -k, k, k).contains(down)) {
        select(i);
        break;
      }
    }
    if (selected < 0) {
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
  if (tool == Text || tool == Bubble) {
    dragging = false;
    m.text = QInputDialog::getText(this, "Anotación", "Texto");
    if (m.text.trimmed().isEmpty()) {
      before = {};
      return;
    }
  }
  if (tool == Pen)
    m.points << down;
  page.marks.append(m);
  selected = page.marks.size() - 1;
  if (tool == Text || tool == Bubble) {
    commit(before);
    before = {};
  }
  update();
}
void Canvas::mouseMoveEvent(QMouseEvent *e) {
  if (!dragging)
    return;
  auto q = local(e->position());
  if (tool == Crop)
    crop = QRectF(down, q).normalized();
  else if (tool == Move) {
    auto m = before.marks[selected];
    if (handle < 0) {
      m.shift(q - down);
      if(m.group) for(int i=0;i<page.marks.size();++i)
        if(i!=selected && before.marks[i].group==m.group){
          page.marks[i]=before.marks[i];
          page.marks[i].shift(q-down);
        }
    }
    else if (m.type == Arrow || m.type == Lens) {
      if (handle == 0)
        m.a = q;
      else
        m.b = q;
    } else {
      auto points = handles(m);
      m.a = points[(handle + 2) % 4];
      m.b = q;
    }
    page.marks[selected] = m;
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
  dragging = false;
  bool valid = tool == Step || QLineF(down, local(e->position())).length() >= 1;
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
        return !m.bounds().adjusted(-1, -1, 1, 1).intersects(page.image.rect());
      });
    }
    use(Move);
  }
  if (tool == Move && handle >= 0) {
    auto m = page.marks[selected];
    valid = valid &&
            (m.type == Arrow || m.type == Lens ? QLineF(m.a, m.b).length() >= 1
                                               : !m.bounds().isEmpty());
  }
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
  if (!movable(selected) || tool != Move ||
      (page.marks[selected].type != Text &&
       page.marks[selected].type != Bubble))
    return;
  dragging = false;
  auto s = QInputDialog::getText(this, "Editar", "Texto", QLineEdit::Normal,
                                 page.marks[selected].text);
  if (!s.trimmed().isEmpty()) {
    auto old = page;
    page.marks[selected].text = s;
    commit(old);
  }
}
QByteArray Canvas::project() const {
  QByteArray data;
  QBuffer buf(&data);
  buf.open(QIODevice::WriteOnly);
  if (!page.image.save(&buf, "PNG"))
    return {};
  QJsonArray rows;
  for (auto &m : page.marks) {
    QJsonArray pts;
    for (auto q : m.points)
      pts.append(QJsonArray{q.x(), q.y()});
    QByteArray asset;
    if (m.type == Picture) {
      QBuffer b(&asset);
      b.open(QIODevice::WriteOnly);
      if (!m.asset.save(&b, "PNG"))
        return {};
    }
    rows.append(QJsonArray{m.type, m.a.x(), m.a.y(), m.b.x(), m.b.y(),
                           m.color.name(), m.width, m.text, pts, m.variant,
                           QString::fromLatin1(asset.toBase64()),m.visible,m.locked,
                           m.opacity,m.group,m.name});
  }
  return QJsonDocument(
             QJsonObject{{"version", 3},{"margin",page.margin},{"start",page.start.name()},{"end",page.end.name()},
                         {"first", page.first},
                         {"letters", page.letters},
                         {"brightness", page.brightness},
                         {"contrast", page.contrast},
                         {"saturation", page.saturation},
                         {"png", QString::fromLatin1(data.toBase64())},
                         {"marks", rows}})
      .toJson(QJsonDocument::Compact);
}
bool Canvas::restore(const QByteArray &data) {
  auto root = QJsonDocument::fromJson(data).object();
  int version = root["version"].toInt();
  if ((version < 1 || version > 3) || !root["marks"].isArray())
    return false;
  Page p;
  if(version==3){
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
  if (!p.image.loadFromData(
          QByteArray::fromBase64(root["png"].toString().toLatin1()), "PNG"))
    return false;
  for (auto row : root["marks"].toArray()) {
    auto r = row.toArray();
    if (r.size() != (version == 1 ? 9 : version==2 ? 11 : 16) || !r[8].isArray())
      return false;
    Mark m{r[0].toInt(),
           {r[1].toDouble(), r[2].toDouble()},
           {r[3].toDouble(), r[4].toDouble()},
           QColor(r[5].toString()),
           r[6].toInt(),
           r[7].toString(),
           {}};
    if (version >= 2) {
      m.variant = qBound(0, r[9].toInt(), m.type==Arrow?5:3);
      if(version==3){
        m.visible=m.type==Cover || r[11].toBool(true);
        m.locked=r[12].toBool();
        m.opacity=(m.type==Cover || m.type==Focus)?100:qBound(0,r[13].toInt(100),100);
        m.group=m.type==Cover?0:qBound(0,r[14].toInt(),10000000);
        m.name=r[15].toString().left(64);
      }
      if (m.type == Picture &&
          !m.asset.loadFromData(
              QByteArray::fromBase64(r[10].toString().toLatin1()), "PNG"))
        return false;
    }
    if (m.type < Arrow || m.type > (version == 1 ? Cover : Picture) ||
        m.width < 1 || m.width > 36 || !m.color.isValid())
      return false;
    for (auto pair : r[8].toArray()) {
      auto a = pair.toArray();
      if (a.size() != 2)
        return false;
      m.points << QPointF(a[0].toDouble(), a[1].toDouble());
    }
    p.marks << m;
  }
  load(p);
  return true;
}
