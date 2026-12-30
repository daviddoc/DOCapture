#pragma once
#include <QRect>
#include <QByteArray>

inline bool repeatable(const QByteArray &source, const QByteArray &previous,
                       QSize size, QSize original, QRect area) {
  return !source.isEmpty() && source==previous && size==original &&
         !area.isEmpty() && QRect(QPoint(),size).contains(area);
}
