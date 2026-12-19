#include "texttools.h"
#include <algorithm>
#include <array>
namespace TextTools {
QString normalize(QString s) {
  return s.replace("\r\n", "\n").replace('\r', '\n');
}
QList<Change> suggest(const QString &text) {
  struct Row {
    int start, len;
    QString content;
    bool edge = false;
  };
  QList<Row> rows;
  QMap<QString, QList<int>> top, bottom;
  int pages = 0, base = 0;
  static const QRegularExpression pageNum(
      R"((?:^|\s)(?:p[áa]g(?:ina)?\.?\s*)?\d+(?:\s*(?:/|de)\s*\d+)?$)",
      QRegularExpression::CaseInsensitiveOption);
  for (auto &page : text.split('\f')) {
    int first = -1, last = -1;
    auto lines = page.split('\n');
    int off = base;
    for (const auto &line : lines) {
      if (!line.trimmed().isEmpty()) {
        if (first == -1)
          first = rows.size();
        last = rows.size();
      }
      rows.append({off, int(line.size()), line});
      off += line.size() + 1;
    }
    if (first >= 0) {
      ++pages;
      auto key = [&](int i) {
        auto t = rows[i].content.simplified();
        t.replace(pageNum, " #");
        return t;
      };
      if (last - first >= 2) {
        top[key(first)].append(first);
        bottom[key(last)].append(last);
      }
    }
    base += page.size() + 1;
  }
  if (pages >= 2)
    for (const auto *group : {&top, &bottom})
      for (auto it = group->cbegin(); it != group->cend(); ++it) {
        if (it.key().size() > 110 ||
            it.value().size() < qMax(2, (pages * 2 + 2) / 3))
          continue;
        for (int i : it.value())
          rows[i].edge = true;
      }
  QList<Change> out;
  static const QRegularExpression spaces(
      R"((?<=\S) {2,}(?=\S)|(?<=\S) +(?=[,.;:!?]))");
  static const QRegularExpression bullet(
      R"(^\s*(?:[-*•▪–—]|\d+[.)]|[a-zA-Z][.)]|#|>)(?:\s|$))");
  static const QRegularExpression word(R"(\p{L}{2,}[-\x{00ad}]$)");
  static const QRegularExpression lower(R"(^\p{Ll})");
  for (int i = 0; i < rows.size(); ++i) {
    const auto &r = rows[i];
    auto line = r.content.trimmed();
    if (line.isEmpty())
      continue;
    if (r.edge) {
      out.append({r.start,
                  r.len + int(r.start + r.len < text.size() &&
                              text.at(r.start + r.len) == '\n'),
                  {},
                  Margin,
                  false});
      continue;
    }
    if (r.content.contains('\t') || r.content.contains("://") ||
        r.content.startsWith("    "))
      continue;
    auto it = spaces.globalMatch(r.content);
    while (it.hasNext()) {
      auto m = it.next();
      int end = m.capturedEnd();
      bool punct = QString(",.;:!?").contains(r.content.at(end));
      out.append({int(r.start + m.capturedStart()), int(m.capturedLength()),
                  punct ? "" : " ", Spacing, m.capturedLength() < 4});
    }
    if (i + 1 == rows.size() || r.start + r.len >= text.size() ||
        text.at(r.start + r.len) != '\n')
      continue;
    auto &next = rows[i + 1];
    auto rhs = next.content.trimmed();
    if (next.edge || rhs.isEmpty() || next.content.contains('\t') ||
        next.content.startsWith("    ") || bullet.match(rhs).hasMatch() ||
        !lower.match(rhs).hasMatch())
      continue;
    int end = r.start + r.content.lastIndexOf(line) + line.size(),
        start = next.start + next.content.indexOf(rhs);
    if (word.match(line).hasMatch()) {
      out.append({end - 1, start - end + 1, {}, Hyphen, true});
    } else if (!QString(".:;!?…-").contains(line.back()) &&
               !bullet.match(line).hasMatch() && line.size() >= 12 &&
               line.toUpper() != line)
      out.append({end, start - end, " ", Paragraph, true});
  }
  return out;
}
QString apply(const QString &s, const QList<Change> &changes) {
  QString result;
  result.reserve(s.size());
  int pos = 0;
  for (const auto &c : changes)
    if (c.enabled) {
      if (c.start < pos || c.start + c.length > s.size())
        continue;
      result += QStringView(s).mid(pos, c.start - pos);
      result += c.replacement;
      pos = c.start + c.length;
    }
  result += QStringView(s).mid(pos);
  return result;
}
QImage prepare(QImage im, int filter, int turn, bool enlarge) {
  if (im.isNull())
    return {};
  if (turn)
    im = im.transformed(QTransform().rotate(90 * turn));
  if (enlarge && qint64(im.width()) * im.height() <= 8000000)
    im = im.scaled(im.size() * 2, Qt::IgnoreAspectRatio,
                   Qt::SmoothTransformation);
  if (im.hasAlphaChannel()) {
    QImage bg(im.size(), QImage::Format_RGB32);
    bg.fill(Qt::white);
    QPainter p(&bg);
    p.drawImage(0, 0, im);
    p.end();
    im = bg;
  }
  if (filter == 0)
    return im;
  im = im.convertToFormat(QImage::Format_Grayscale8);
  if (filter == 1)
    return im;
  if (filter == 2) {
    im.invertPixels();
    return im;
  }
  // Otsu's threshold from the actual image, ignoring scanline padding.
  std::array<qint64, 256> histogram{};
  double sum = 0;
  for (int y = 0; y < im.height(); ++y) {
    auto row = im.constScanLine(y);
    for (int x = 0; x < im.width(); ++x) {
      ++histogram[row[x]];
      sum += row[x];
    }
  }
  double left = 0, part = 0, total = double(im.width()) * im.height(),
         best = -1;
  int cutoff = 127;
  for (int i = 0; i < 256; ++i) {
    left += histogram[i];
    part += i * double(histogram[i]);
    if (!left || left == total)
      continue;
    double delta = part / left - (sum - part) / (total - left),
           score = left * (total - left) * delta * delta;
    if (score > best) {
      best = score;
      cutoff = i;
    }
  }
  for (int y = 0; y < im.height(); ++y) {
    auto row = im.scanLine(y);
    for (int x = 0; x < im.width(); ++x)
      row[x] = row[x] > cutoff ? 255 : 0;
  }
  return im;
}
QStringList languages(const QString &out) {
  QStringList list;
  static const QRegularExpression name(R"(^[A-Za-z0-9_]+(?:/[A-Za-z0-9_]+)?$)");
  for (auto line : out.split('\n')) {
    line = line.trimmed();
    if (name.match(line).hasMatch() && line != "osd" && line != "equ" &&
        !list.contains(line))
      list << line;
  }
  list.sort();
  if (list.removeAll("spa"))
    list.prepend("spa");
  if (list.contains("spa") && list.contains("eng"))
    list << "spa+eng";
  return list;
}
QString format(QString text, bool markdown) {
  text.replace("\f", markdown ? "\n\n---\n\n" : "\n\n");
  if (markdown) {
    text.replace(QRegularExpression("(?m)^([ ]*)[•▪] +"), "\\1- ");
  }
  return text;
}
} // namespace TextTools
