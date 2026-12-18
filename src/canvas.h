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
  bool visible=true, locked=false;
  int opacity=100, group=0;
  QString name;
  QColor fill;
  bool outline=true;
  int angle=0;
  QSizeF boxSize;
  int fontPixels=0;
  QRectF bounds() const;
  QTransform transform() const;
  QRectF extent() const { return transform().mapRect(bounds()); }
  static bool shape(int t){return t==Box || t==Oval || t==Bubble;}
  static bool rotates(int t){return t>=Arrow && t<=Picture && t!=Cover && t!=Lens;}
  void resizeTo(QRectF rect);
  void shift(QPointF d);
};
struct Page {
  QImage image;
  QList<Mark> marks;
  int brightness = 0, contrast = 0, saturation = 0, first = 1;
  bool letters = false;
  int margin=0;
  QColor start{"#2563eb"}, end{"#0b1c34"};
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
  QList<int> others;
  QList<QLineF> guides;
  Mark selectionBox(const Page &doc) const;
  QPointF snap(QPointF delta);
  void transformSet(QPointF q, bool precise);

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
  bool grid=true, snapping=true;
  QList<int> selection() const {
    auto ids=others;
    if(selected>=0) ids.append(selected);
    return ids;
  }
  bool multiple() const { return !others.isEmpty(); }
  void toggleSelection(int i);
  void applyPreset(const Mark &style);
  int tool = Move, selected = -1, widthPx = 6;
  QColor ink = "#ffd45c";
  const Page &doc() const { return page; }
  void load(Page p);
  void select(int i);
  void use(int t);
  void style(QColor c, int w);
  QColor fills[Picture+1];
  bool noStroke[Picture+1]={};
  void shapeStyle(QColor fill,bool outline);
  void rotateMark(int degrees);
  int bubblePixels=22;
  void bubbleFont(int size);
  void nudge(QPointF by);
  int cropRatio=0;
  void adjust(double factor);
  void erase();
  int defaults[Picture + 1] = {};
  void variant(int t, int value);
  void numbering(int first, bool letters);
  void colors(int b, int c, int s);
  bool insertImage(QImage image, int layout, int gap);
  bool layer(int i,bool visible,bool locked,int opacity,QString name);
  bool movable(int i) const;
  bool arrange(QList<int> ids,int op);
  void backdrop(int margin,QColor start,QColor end);
  void paintBackdrop(QPainter &p) const;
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
