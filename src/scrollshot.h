#pragma once
#include <QtWidgets>

namespace ScrollShot {
enum Result { Added, Duplicate, Uncertain, Limit, Invalid };
class Series {
  QImage last, joined;
  int frames=0;
public:
  Result append(const QImage &frame);
  const QImage &image() const { return joined; }
  int count() const { return frames; }
};
enum Decision { Cancel, Continue, Edit };
Decision review(const Series &series, QString reason, bool resume);
}
