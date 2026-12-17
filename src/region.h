#pragma once
#include <QtWidgets>

class Region : public QDialog {
public:
  enum Action { Edit = 20, Copy, Save, Pin, Ocr, Lens, QuickText };
  explicit Region(QImage image, QRect last = {}, bool quick = false);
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
  QImage source;
  QRect area, previous, original;
  QPoint anchor, hover;
  QWidget *bar;
  bool loupe = true;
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
