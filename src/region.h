#pragma once
#include <QtWidgets>

class Region : public QDialog {
public:
  enum Action { Edit = 20, Copy, Save, Pin, Ocr, Lens, QuickText };
  explicit Region(QImage image, QRect last = {}, bool quick = false, bool scrolling = false);
  void detectElements() { elements=true; loupe=false; }
  int pick(bool workspace);
  static QRectF viewport(QRect screen, QRect desktop, QSize image);
  enum Marker { Cross, Square, Both };
  void setMarker(int value) { marker = qBound(0,value,2); update(); }
  int markerStyle() const { return marker; }
  QRect selection() const { return area; }
  QImage resultImage() const {
    return area.isEmpty() ? QImage() : source.copy(area);
  }

protected:
  void paintEvent(QPaintEvent *) override;
  void mousePressEvent(QMouseEvent *) override;
  void mouseMoveEvent(QMouseEvent *) override;
  void mouseReleaseEvent(QMouseEvent *) override;
  void keyPressEvent(QKeyEvent *) override;
  void resizeEvent(QResizeEvent *) override;

private:
  void wheelEvent(QWheelEvent *) override;
  bool elements=false;
  QRect proposal;
  QList<QRect> choices;
  int level=0;
  QList<Region*> peers;
  QRectF desktopFrame;
  bool series=false, active=true, fast=false;
  void share();
  QImage source;
  QRect area, previous, original;
  QPoint anchor, hover{-1,-1};
  int highlighted=0;
  void updatePointer(QPointF p);
  QWidget *bar;
  bool loupe = true;
  int marker = Cross;
  int drag = 0;
  QRectF frame() const;
  QRectF displayArea() const;
  QPoint pixel(QPointF p) const;
  int hit(QPointF p) const;
  void layoutBar();
  void track(QPointF p);
  void finish(int code);
};

class PinWindow : public QWidget {
  QImage image;
  QPoint offset;

public:
  explicit PinWindow(QImage img);

protected:
  void paintEvent(QPaintEvent *) override;
  void mousePressEvent(QMouseEvent *) override;
  void mouseMoveEvent(QMouseEvent *) override;
  void wheelEvent(QWheelEvent *) override;
  void contextMenuEvent(QContextMenuEvent *) override;
};
