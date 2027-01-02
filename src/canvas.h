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
  TutorialMark,
  StrokeMark,
  Picture
};
struct Shadow {
  bool enabled=false;
  QPoint offset{5,6};
  int blur=5;
  QColor color{0,0,0,115};
  void paint(QPainter &out,QRectF bounds,QSize size,const std::function<void(QPainter&)> &draw) const;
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
  Shadow shadow;
  bool customPoint=false;
  QPointF control;
  QJsonArray rich;
  QJsonObject styleData() const;
  void readStyle(const QJsonObject &obj);
  bool hasPoint() const {return (type==Arrow && (variant==4 || variant==7))||(type==Bubble && variant!=2);}
  QPointF point() const;
  bool cubic() const {return type==Arrow && variant==7;}
  QPointF secondPoint() const;
  QPainterPath curve() const;
  bool hit(QPointF pos,double pad) const;
  static bool canShadow(int t){return t==Arrow || t==Box || t==Oval || t==Text || t==Step || t==Bubble || t==Pen || t==Picture || t==TutorialMark || t==StrokeMark;}
  QRectF lensSource() const {
    const double r=width*12./(2+variant);
    return QRectF(a.x()-r,a.y()-r,2*r,2*r);
  }
  QRectF bounds() const;
  QTransform transform() const;
  QRectF extent() const;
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
  quint64 revision=0;
  QString label(int index) const;
};
// Editable state outlives the widget. Temporary paint buffers stay with Canvas.
struct CanvasSession {
  QRectF crop;
  Page page;
  quint64 nextRevision=0;
  QList<Page> past, future;
  QList<int> others;
  double zoom = 0; // zero follows the viewport
  bool grid=true, snapping=true;
  Shadow shadows[Picture+1];
  QJsonArray textStyle[Picture+1];
  int tool = Move, selected = -1, widthPx = 6;
  QColor ink = "#ffd45c";
  QColor fills[Picture+1];
  bool noStroke[Picture+1]={};
  int bubblePixels=22;
  int cropRatio=0;
  int defaults[Picture + 1] = {};
};
class Canvas : public QWidget, public CanvasSession {
  Q_OBJECT
  mutable QImage cache;
  mutable qint64 key = 0;
  mutable std::array<int, 3> settings{};
  const QImage &adjusted() const;
  static QImage compositeOf(const Page &page,const QImage &adjustedImage);
  QImage composite() const {return compositeOf(page,adjusted());}
  static QImage snapshotImage(const Page &page);
  static void drawBackdrop(QPainter &p,const Page &page);
  static QImage applyAdjustments(const Page &page);
  static void paintAnnotation(QPainter &p,const Mark &m,int n,const QImage &bg,const Page &page);
  QPointF down;
  bool dragging = false;
  int handle = -1;
  double ratio = 1;
  QRectF frame;
  QRectF marquee;
  bool selecting=false;
  Page before;
  QList<QLineF> guides;
  Mark selectionBox(const Page &doc) const;
  QPointF snap(QPointF delta);
  void transformSet(QPointF q, bool precise);

  QPointF local(QPointF p) const;
  void commit(Page old);
  void paintContent(QPainter &p, bool guide = false) const;

protected:
  void paintEvent(QPaintEvent *) override;
  void mousePressEvent(QMouseEvent *) override;
  void mouseMoveEvent(QMouseEvent *) override;
  void mouseReleaseEvent(QMouseEvent *) override;
  void contextMenuEvent(QContextMenuEvent *) override;
  void mouseDoubleClickEvent(QMouseEvent *) override;

public:
  Canvas();
  void resume(CanvasSession &&state){
    static_cast<CanvasSession&>(*this)=std::move(state);
    setCursor(tool==Move ? Qt::ArrowCursor : tool==Text || tool==Bubble ? Qt::IBeamCursor : Qt::CrossCursor);
    updateViewSize();
  }
  QList<int> selection() const {
    auto ids=others;
    if(selected>=0) ids.append(selected);
    return ids;
  }
  bool multiple() const { return !others.isEmpty(); }
  void toggleSelection(int i);
  void applyPreset(const Mark &style);
  void changeShadow(Shadow value);
  void editText();
  void resetPoint();
  const Page &doc() const { return page; }
  void load(Page p);
  void applyDocument(const QImage &image);
  void select(int i);
  void use(int t);
  void style(QColor c, int w);
  void shapeStyle(QColor fill,bool outline);
  void rotateMark(int degrees);
  void bubbleFont(int size);
  void nudge(QPointF by);
  void adjust(double factor);
  double viewScale() const;
  void updateViewSize();
  void erase();
  QString keyLabel="Ctrl + C";
  void changeKeys(QString keys);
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
  static constexpr qint64 maxSvgBytes=256LL*1024*1024;
  static bool writeLayers(QIODevice &out,const Page &page,bool flat);
  static QString restriction(const Page &page);
  static bool decodeSvg(const QByteArray &bytes,Page &page,QString &error);
  bool restoreSvg(const QByteArray &data,QString &error);
  QString svgRestriction() const;
  bool writeSvg(QIODevice &out,bool flatten) const;
  static constexpr qint64 maxProjectBytes=256LL*1024*1024;

  bool inGesture() const { return dragging; }
  static QByteArray encode(const Page &page);
  QByteArray project() const {return encode(page);}
  QByteArray flattenedProject() const;
  bool restore(const QByteArray &data);
signals:
  void replaced();
  void changed();
  void picked();
  void contextRequested(QPoint global);
};
