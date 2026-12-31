#define main docapture_entry
#include "main.cpp"
#undef main
#include <QtTest>
#define CHECK(x) if(!(x)){qWarning()<<"FAIL"<<#x;return 1;}
int main(int argc,char **argv){
  QApplication app(argc,argv);
  if(app.platformName()!="offscreen")return 2;
  QTemporaryDir tmp;
  qputenv("XDG_CONFIG_HOME",tmp.path().toUtf8());
  app.setStyle("Fusion");
  Theme::apply(0);
  Editor e(true);e.show();QTest::qWait(50);
  auto c=e.findChild<Canvas*>();
  QAction *close=nullptr;
  for(auto a:e.findChildren<QAction*>())if(a->text()=="Cerrar imagen")close=a;
  CHECK(close && !close->isEnabled());
  QImage secret(400,200,QImage::Format_RGB32);secret.fill(Qt::red);
  c->load({secret,{{Cover,{150,50},{250,150},Qt::black,4}}});
  c->select(0);e.activateWindow();QTest::qWait(100);
  auto center=c->rect().center();
  app.clipboard()->setText("sin cambios");
  QTest::mousePress(c,Qt::LeftButton,{},center);
  QTest::mouseMove(c,center+QPoint(c->width()/4,0));
  CHECK(c->inGesture() && c->renderImage().pixelColor(200,100)==Qt::red);
  QTest::keyClick(&e,Qt::Key_C,Qt::ControlModifier);
  CHECK(app.clipboard()->text()=="sin cambios");
  QTest::keyClick(&e,Qt::Key_Escape);
  QTest::mouseRelease(c,Qt::LeftButton,{},center);
  CHECK(!c->inGesture());
  QTest::keyClick(&e,Qt::Key_C,Qt::ControlModifier);
  CHECK(app.clipboard()->image().pixelColor(200,100)==Qt::black);
  qInfo()<<"OK clipboard unchanged during drag and covered after Escape";
  QImage bg(960,540,QImage::Format_RGB32);bg.fill(Qt::white);
  c->load({bg,{{Box,{20,20},{90,90},Qt::green,3}}});
  c->select(0);c->duplicate();CHECK(close->isEnabled() && c->canUndo());
  auto answer=[&](QMessageBox::StandardButton b){
    QTimer::singleShot(40,[b]{
      auto msg=qobject_cast<QMessageBox*>(qApp->activeModalWidget());
      if(!msg)std::exit(5);
      msg->button(b)->click();
    });
    e.activateWindow(); QTest::qWait(10);
    QTest::keyClick(&e,Qt::Key_W,Qt::ControlModifier);
    qInfo()<<e.isVisible()<<close->isEnabled()<<c->doc().image.isNull()<<c->canUndo()<<c->canRedo();
  };
  answer(QMessageBox::Cancel); CHECK(c->doc().marks.size()==2 && c->canUndo());
  answer(QMessageBox::Discard);CHECK(e.isVisible() && !close->isEnabled() && c->doc().image.isNull() && !c->canUndo() && !c->canRedo());
  for(bool fast:{false,true})for(int width:{1200,820,640,390}){
    Region r(bg,{},fast);r.resize(width,520);r.show();QTest::qWait(15);
    QTest::keyClick(&r,Qt::Key_A,Qt::ControlModifier);
    auto bar=r.findChild<QWidget*>("quick");CHECK(bar && bar->isVisible() && r.rect().contains(bar->geometry()));
    auto buttons=bar->findChildren<QPushButton*>();CHECK(buttons.size()==(fast?7:8));
    for(auto b:buttons){
      CHECK(!b->icon().isNull() && !b->text().isEmpty() && bar->rect().contains(b->geometry()));
      for(auto a:buttons)if(a!=b)CHECK(!a->geometry().intersects(b->geometry()));
    }
    if(!fast)bar->grab().save(tmp.path()+"/bar"+QString::number(width)+".png");
    if(!fast && qEnvironmentVariableIsSet("DOCAPTURE_PREVIEW"))bar->grab().save("/tmp/bar"+QString::number(width)+".png");
    buttons.last()->click();CHECK(!r.isVisible());
  }
  qInfo()<<"OK Ctrl+W cancel/discard, empty canvas, undo reset, 8 normal/quick layouts";
}
