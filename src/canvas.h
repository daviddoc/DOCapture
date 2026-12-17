#pragma once
#include <QtWidgets>
#include <array>

enum Tool {
  Move,
  Crop,
  Arrow,
  Box,
  Oval,
  Step,
  Text,
  Pen,
  Cover,
  Highlight,
  Bubble,
  Mosaic,
  Blur,
  Focus,
  Lens,
  Picture
};
struct Mark {
  int type;
  QPointF a, b;
  QColor color;
  int width;
  QString text;
  QPolygonF points;
  int variant = 0;
  QImage asset;
  QRectF bounds() const;
  void shift(QPointF d);
};
struct Page {
  QImage image;
  QList<Mark> marks;
  int brightness = 0, contrast = 0, saturation = 0, first = 1;
  bool letters = false;
  QString label(int index) const;
};
class Canvas : public QWidget {
  Q_OBJECT
  Page page;
  mutable QImage cache;
  mutable qint64 key = 0;
  mutable std::array<int, 3> settings{};
  const QImage &adjusted() const;
  QImage ground() const;
  QList<Page> past, future;
  QPointF down;
  bool dragging = false;
  int handle = -1;
  double ratio = 1;
  QRectF frame;
  QRectF crop;
  Page before;
  double zoom = 1;
  QPointF local(QPointF p) const;
  void commit(Page old);
  void paintContent(QPainter &p, bool guide = false) const;

protected:
  void paintEvent(QPaintEvent *) override;
  void mousePressEvent(QMouseEvent *) override;
  void mouseMoveEvent(QMouseEvent *) override;
  void mouseReleaseEvent(QMouseEvent *) override;
  void mouseDoubleClickEvent(QMouseEvent *) override;

public:
  Canvas();
  int tool = Move, selected = -1, widthPx = 6;
  QColor ink = "#ffd45c";
  const Page &doc() const { return page; }
  void load(Page p);
  void select(int i);
  void use(int t);
  void style(QColor c, int w);
  void adjust(double factor);
  void erase();
  int defaults[Picture + 1] = {};
  void variant(int t, int value);
  void numbering(int first, bool letters);
  void colors(int b, int c, int s);
  bool insertImage(QImage image, int layout, int gap);
  void duplicate();
  void reorder(int delta);
  void undo(bool redo = false);
  bool canUndo() const { return !past.empty(); }
  bool canRedo() const { return !future.empty(); }
  QImage renderImage() const;
  QByteArray project() const;
  bool restore(const QByteArray &data);
signals:
  void changed();
  void picked();
};
