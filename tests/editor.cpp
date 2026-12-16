#include "canvas.h"
#include <QtTest>
class EditorTest : public QObject {
  Q_OBJECT
  Canvas c;
  void drag(int tool, QPoint a, QPoint b) {
    c.use(tool);
    QTest::mousePress(&c, Qt::LeftButton, {}, a);
    QTest::mouseMove(&c, b);
    QTest::mouseRelease(&c, Qt::LeftButton, {}, b);
  }
private slots:
  void init() {
    QImage im(400, 200, QImage::Format_RGB32);
    im.fill(Qt::white);
    c.resize(430, 230);
    c.load({im, {}});
    c.show();
    c.repaint();
    QCoreApplication::processEvents();
  }
  void marks() {
    for (int t : {Arrow, Oval, Box, Step, Pen, Cover})
      drag(t, {80, 70}, {170, 110});
    QCOMPARE(c.doc().marks.size(), 6);
    QCOMPARE(c.renderImage().pixelColor(100, 80), QColor(Qt::black));
    c.undo();
    QCOMPARE(c.doc().marks.size(), 5);
    c.undo(true);
    QCOMPARE(c.doc().marks.size(), 6);
  }
  void crop() {
    drag(Step, {95, 75}, {95, 75});
    drag(Crop, {265, 165}, {65, 65});
    QCOMPARE(c.doc().image.size(), QSize(200, 100));
    QCOMPARE(c.doc().marks.first().a, QPointF(30, 10));
    c.undo();
    QCOMPARE(c.doc().image.size(), QSize(400, 200));
  }
  void move() {
    drag(Step, {100, 100}, {100, 100});
    drag(Move, {100, 100}, {150, 110});
    QCOMPARE(c.doc().marks.first().a, QPointF(135, 95));
    c.erase();
    QVERIFY(c.doc().marks.isEmpty());
    c.undo();
    QCOMPARE(c.doc().marks.size(), 1);
  }
  void persistence() {
    drag(Arrow, {25, 25}, {220, 160});
    drag(Step, {95, 75}, {95, 75});
    auto bytes = c.project();
    Canvas copy;
    QVERIFY(copy.restore(bytes));
    QCOMPARE(copy.renderImage(), c.renderImage());
    QVERIFY(!copy.restore("{}"));
    QVERIFY(!copy.restore(bytes.left(50)));
    QCOMPARE(copy.doc().marks.size(), 2);
  }
  void branch() {
    drag(Box, {80, 70}, {170, 110});
    c.undo();
    drag(Oval, {20, 25}, {98, 88});
    QVERIFY(!c.canRedo());
  }
  void exportClean() {
    drag(Box, {90, 70}, {130, 120});
    auto image = c.renderImage();
    c.select(-1);
    QCOMPARE(c.renderImage(), image);
    QCOMPARE(c.doc().image.pixelColor(75, 55), QColor(Qt::white));
  }
};
QTEST_MAIN(EditorTest)
#include "editor.moc"
