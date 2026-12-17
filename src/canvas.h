#pragma once
#include <QtWidgets>

enum Tool { Move, Crop, Arrow, Box, Oval, Step, Text, Pen, Cover };
struct Mark {
  int type;
  QPointF a, b;
  QColor color;
  int width;
  QString text;
  QPolygonF points;
  QRectF bounds() const;
  void shift(QPointF d);
};
struct Page {
  QImage image;
  QList<Mark> marks;
};
class Canvas : public QWidget {
  Q_OBJECT
  Page page;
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
