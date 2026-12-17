#include "canvas.h"
#include "region.h"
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
  void selectReverseAndScale() {
    QImage img(1600, 800, QImage::Format_RGB32);
    img.fill(Qt::red);
    img.setPixelColor(200, 100, Qt::cyan);
    Region r(img);
    r.resize(800, 600);
    r.show();
    QCoreApplication::processEvents();
    QTest::mousePress(&r, Qt::LeftButton, {}, QPoint(500, 350));
    QTest::mouseRelease(&r, Qt::LeftButton, {}, QPoint(100, 150));
    QCOMPARE(r.selection(), QRect(200, 100, 800, 400));
    QCOMPARE(r.resultImage().pixelColor(0, 0), QColor(Qt::cyan));
    QTest::keyClick(&r, Qt::Key_Right);
    QTest::keyClick(&r, Qt::Key_Left, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(r.selection(), QRect(201, 100, 790, 400));
    QTest::keyClick(&r, Qt::Key_C, Qt::ControlModifier);
    QCOMPARE(r.result(), int(Region::Copy));
  }
  void repeatAndMove() {
    Region r(c.doc().image, QRect(20, 30, 120, 70));
    r.resize(800, 400);
    r.show();
    QTest::keyClick(&r, Qt::Key_R);
    QCOMPARE(r.selection(), QRect(20, 30, 120, 70));
    QTest::mousePress(&r, Qt::LeftButton, {}, QPoint(90, 110));
    QTest::mouseRelease(&r, Qt::LeftButton, {}, QPoint(10, 10));
    QCOMPARE(r.selection(), QRect(0, 0, 120, 70));
    QTest::mousePress(&r, Qt::LeftButton, {}, QPoint(240, 140));
    QTest::mouseRelease(&r, Qt::LeftButton, {}, QPoint(320, 180));
    QCOMPARE(r.selection(), QRect(0, 0, 160, 90));
    QTest::keyClick(&r, Qt::Key_A, Qt::ControlModifier);
    QCOMPARE(r.selection(), c.doc().image.rect());
    QTest::keyClick(&r, Qt::Key_Escape);
    QCOMPARE(r.result(), int(QDialog::Rejected));
  }
  void emptyAndBoundaries() {
    Region r(c.doc().image, QRect(500, 30, 5, 5));
    r.resize(800, 400);
    r.show();
    QTest::keyClick(&r, Qt::Key_R);
    QVERIFY(r.selection().isEmpty());
    QTest::keyClick(&r, Qt::Key_Return);
    QVERIFY(r.isVisible());
    QTest::keyClick(&r, Qt::Key_A, Qt::ControlModifier);
    QTest::keyClick(&r, Qt::Key_Right);
    QTest::keyClick(&r, Qt::Key_Down, Qt::ControlModifier);
    QCOMPARE(r.selection(), c.doc().image.rect());
    QTest::keyClick(&r, Qt::Key_F);
    QCOMPARE(r.result(), int(Region::Pin));
  }
  void init() {
    QImage im(400, 200, QImage::Format_RGB32);
    im.fill(Qt::white);
    c.resize(430, 230);
    c.load({im, {}});
    c.show();
    c.repaint();
    QCoreApplication::processEvents();
  }
  void resizeObject() {
    drag(Box, {70, 80}, {140, 160});
    c.select(0);
    QTest::mousePress(&c, Qt::LeftButton, {}, QPoint(140, 160));
    QTest::mouseRelease(&c, Qt::LeftButton, {}, QPoint(180, 185));
    QCOMPARE(c.doc().marks.first().bounds().size(), QSizeF(110, 105));
    c.undo();
    QCOMPARE(c.doc().marks.first().bounds().size(), QSizeF(70, 80));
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
