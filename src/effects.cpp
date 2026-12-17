#include "canvas.h"
#include <cmath>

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
  if (selected < 0 || page.marks[selected].type != t ||
      page.marks[selected].variant == value)
    return;
  auto old = page;
  page.marks[selected].variant = value;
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
  if (selected < 0 || dragging)
    return;
  auto old = page;
  auto m = page.marks[selected];
  m.shift({16, 16});
  page.marks.append(m);
  selected = page.marks.size() - 1;
  commit(old);
}
void Canvas::reorder(int delta) {
  int i = selected + delta;
  if (dragging || selected < 0 || i < 0 || i >= page.marks.size())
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
  cache = page.image.convertToFormat(QImage::Format_ARGB32);
  settings = params;
  key = page.image.cacheKey();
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
QImage Canvas::ground() const {
  QImage result = adjusted();
  QPainterPath holes;
  holes.setFillRule(Qt::WindingFill);
  for (auto &m : page.marks) {
    if (m.type == Focus) {
      holes.addRoundedRect(m.bounds(), 12, 12);
      continue;
    }
    if (m.type != Picture && m.type != Blur && m.type != Mosaic)
      continue;
    if (result.format() != QImage::Format_ARGB32_Premultiplied)
      result = result.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    auto r = m.bounds();
    auto clip = r.toAlignedRect().intersected(result.rect());
    if (clip.isEmpty())
      continue;
    if (m.type == Picture) {
      QPainter p(&result);
      p.setRenderHints(QPainter::Antialiasing |
                       QPainter::SmoothPixmapTransform);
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
    if (m.type == Blur)
      soften(patch, m.width);
    else
      patch = patch.scaled(qMax(1, clip.width() / (2 * m.width)),
                           qMax(1, clip.height() / (2 * m.width)),
                           Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    QPainter p(&result);
    p.setCompositionMode(QPainter::CompositionMode_Source);
    p.drawImage(clip, patch);
  }
  if (!holes.isEmpty()) {
    QPainterPath full;
    full.addRect(result.rect());
    QPainter p(&result);
    p.fillPath(full.subtracted(holes), QColor(3, 8, 19, 155));
  }
  for (auto &m : page.marks)
    if (m.type == Cover) {
      QPainter p(&result);
      p.fillRect(m.bounds().toAlignedRect(), Qt::black);
    }
  return result;
}
