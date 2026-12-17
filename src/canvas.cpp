#include "canvas.h"
#include <cmath>

static QFont fontFor(int w) {
  QFont f;
  f.setPixelSize(w * 5);
  f.setBold(true);
  return f;
}
QRectF Mark::bounds() const {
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
  if (selected >= 0) {
    auto old = page;
    page.marks[selected].color = c;
    page.marks[selected].width = w;
    commit(old);
  }
}
void Canvas::erase() {
  if (selected < 0 || dragging)
    return;
  auto old = page;
  page.marks.removeAt(selected);
  selected = -1;
  commit(old);
}
static QList<QPointF> handles(const Mark &m) {
  if (m.type == Arrow)
    return {m.a, m.b};
  if (m.type == Box || m.type == Oval || m.type == Cover) {
    auto r = m.bounds();
    return {r.topLeft(), r.topRight(), r.bottomRight(), r.bottomLeft()};
  }
  return {};
}
void Canvas::paintContent(QPainter &p, bool guide) const {
  p.drawImage(0, 0, page.image);
  p.setRenderHint(QPainter::Antialiasing);
  int n = 0;
  for (auto &m : page.marks) {
    p.save();
    p.setPen(
        QPen(m.color, m.width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    auto r = m.bounds();
    switch (m.type) {
    case Arrow: {
      p.drawLine(m.a, m.b);
      QLineF ln(m.b, m.a);
      auto angle = ln.angle();
      ln.setLength(qMin(4. * m.width, ln.length() * .6));
      for (auto off : {-28, 28}) {
        ln.setAngle(angle + off);
        p.drawLine(ln);
      }
      break;
    }
    case Box:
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
    case Step:
      p.setPen(Qt::NoPen);
      p.setBrush(m.color);
      p.drawEllipse(r);
      p.setFont(fontFor(m.width));
      p.setPen(m.color.lightness() > 130 ? Qt::black : Qt::white);
      p.drawText(r, Qt::AlignCenter, QString::number(++n));
      break;
    case Text:
      p.setFont(fontFor(m.width));
      p.drawText(m.a, m.text);
      break;
    }
    p.restore();
  }
  if (guide && selected >= 0) {
    p.setPen(QPen(Qt::white, 1 / ratio, Qt::DashLine));
    p.drawRect(page.marks[selected].bounds().adjusted(-6, -6, 6, 6));
    if (tool == Move) {
      p.setPen(QPen(QColor("#162029"), 1 / ratio));
      p.setBrush(QColor("#71e4cf"));
      for (auto point : handles(page.marks[selected]))
        p.drawEllipse(point, 5 / ratio, 5 / ratio);
    }
  }
}
QImage Canvas::renderImage() const {
  if (page.image.isNull())
    return {};
  QImage out(page.image.size(), QImage::Format_ARGB32_Premultiplied);
  out.fill(Qt::transparent);
  QPainter p(&out);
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
  QSizeF size = page.image.size();
  size.scale(QSizeF(width() - 30, height() - 30), Qt::KeepAspectRatio);
  size *= qMin(1., zoom);
  frame = QRectF((width() - size.width()) / 2, (height() - size.height()) / 2,
                 size.width(), size.height());
  ratio = size.width() / page.image.width();
  p.translate(frame.topLeft());
  p.scale(ratio, ratio);
  p.setClipRect(page.image.rect());
  p.setRenderHint(QPainter::SmoothPixmapTransform);
  paintContent(p, true);
  if (!crop.isEmpty()) {
    QPainterPath path;
    path.addRect(page.image.rect());
    path.addRect(crop);
    p.fillPath(path, QColor(0, 0, 0, 145));
    p.setPen(QPen(QColor("#71e4cf"), 2 / ratio));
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
  if (tool == Move && selected >= 0) {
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
    for (int i = page.marks.size() - 1; i >= 0; --i)
      if (page.marks[i].bounds().adjusted(-k, -k, k, k).contains(down)) {
        select(i);
        break;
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
  Mark m{tool, down, down, ink, widthPx, {}, {}};
  if (tool == Text) {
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
  if (tool == Text) {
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
    if (handle < 0)
      m.shift(q - down);
    else if (m.type == Arrow) {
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
    valid = valid && (m.type == Arrow ? QLineF(m.a, m.b).length() >= 1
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
  if (selected < 0 || tool != Move || page.marks[selected].type != Text)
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
    rows.append(QJsonArray{m.type, m.a.x(), m.a.y(), m.b.x(), m.b.y(),
                           m.color.name(), m.width, m.text, pts});
  }
  return QJsonDocument(
             QJsonObject{{"version", 1},
                         {"png", QString::fromLatin1(data.toBase64())},
                         {"marks", rows}})
      .toJson(QJsonDocument::Compact);
}
bool Canvas::restore(const QByteArray &data) {
  auto root = QJsonDocument::fromJson(data).object();
  if (root["version"].toInt() != 1 || !root["marks"].isArray())
    return false;
  Page p;
  if (!p.image.loadFromData(
          QByteArray::fromBase64(root["png"].toString().toLatin1()), "PNG"))
    return false;
  for (auto row : root["marks"].toArray()) {
    auto r = row.toArray();
    if (r.size() != 9 || !r[8].isArray())
      return false;
    Mark m{r[0].toInt(),
           {r[1].toDouble(), r[2].toDouble()},
           {r[3].toDouble(), r[4].toDouble()},
           QColor(r[5].toString()),
           r[6].toInt(),
           r[7].toString(),
           {}};
    if (m.type < Arrow || m.type > Cover || m.width < 1 || m.width > 36 ||
        !m.color.isValid())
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
