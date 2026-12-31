#include "editor.h"
#include <QtTest>
#define CHECK(x) if(!(x)){qWarning()<<"FAIL"<<#x;return 1;}
int main(int argc,char **argv){
  QApplication app(argc,argv);
  if(app.platformName()!="offscreen")return 2;
  app.setQuitOnLastWindowClosed(false);
  QTemporaryDir tmp;
  qputenv("XDG_CONFIG_HOME",tmp.path().toUtf8());
  prepareEditor();
  Editor editor(true);editor.resize(1280,740);editor.show();QTest::qWait(100);
  auto home=editor.findChild<QWidget*>("home");
  auto capture=[&](QString tag,QWidget *w){
    QTest::qWait(100);
    auto img=w->grab();
    if(qEnvironmentVariableIsSet("DOCAPTURE_UI_PREVIEW"))img.save(tag+".png");
    return img.toImage();
  };
  CHECK(home && home->isVisible());
  capture("inicio",&editor);
  editor.resize(800,600);
  QTest::qWait(50);
  auto hint=home->findChild<QLabel*>("hint");
  CHECK(hint && hint->isVisible());
  app.clipboard()->setText("solo texto");
  QTest::keyClick(&editor,Qt::Key_V,Qt::ControlModifier);
  CHECK(home->isVisible() && hint->text().contains("portapapeles"));
  editor.resize(1280,740);
  QTest::qWait(50);
  QTest::keyClick(&editor,Qt::Key_F10);QTest::qWait(60);
  auto menu=qobject_cast<QMenu*>(app.activePopupWidget());
  CHECK(menu && menu->actions().size()>=6);menu->hide();
  editor.activateWindow();QTest::qWait(30);
  bool found=false;
  QTimer::singleShot(100,[&]{
    auto d=qobject_cast<QDialog*>(app.activeModalWidget());
    if(d){found=d->windowTitle()=="Buscar comando";d->reject();}
  });
  QTest::keyClick(&editor,Qt::Key_K,Qt::ControlModifier);CHECK(found);
  editor.activateWindow();QTest::qWait(30);
  QTest::keyClick(&editor,Qt::Key_R,Qt::ControlModifier|Qt::ShiftModifier);
  QTest::qWait(100);
  QDialog *studio=nullptr;
  for(auto w:app.topLevelWidgets())if(w->objectName()=="studio" && w->isVisible())studio=qobject_cast<QDialog*>(w);
  CHECK(studio && studio->isMaximized());
  auto shot=capture("studio",studio);
  studio->reject();QTest::qWait(50);CHECK(editor.isVisible());
  auto path=tmp.filePath("studio.png");CHECK(shot.save(path));
  QMimeData mime;mime.setUrls({QUrl::fromLocalFile(path)});
  QDragEnterEvent drag({50,70},Qt::CopyAction,&mime,Qt::LeftButton,Qt::NoModifier);
  QApplication::sendEvent(&editor,&drag);CHECK(drag.isAccepted());
  QDropEvent drop(QPointF(50,70),Qt::CopyAction,&mime,Qt::LeftButton,Qt::NoModifier);
  QApplication::sendEvent(&editor,&drop);
  auto c=editor.findChild<Canvas*>();
  CHECK(drop.isAccepted() && c && c->doc().image.size()==shot.size() && !home->isVisible());
  // Three unchanged samples pause the series. Resume, then cancel from the shortcut.
  editor.series.emplace();
  editor.appendFrame(shot);
  CHECK(editor.series && editor.nextFrame.isActive());
  editor.appendFrame(shot);
  editor.appendFrame(shot);
  QTimer::singleShot(60,[]{
    if(auto dlg=qobject_cast<QDialog*>(QApplication::activeModalWidget())){
      for(auto b:dlg->findChildren<QPushButton*>())if(b->text()=="Continuar"){b->click();return;}
      dlg->reject();
    }
  });
  editor.appendFrame(shot);
  CHECK(editor.series && editor.nextFrame.isActive() && editor.idleFrames==0);
  QTimer::singleShot(60,[]{
    if(auto dlg=qobject_cast<QDialog*>(QApplication::activeModalWidget()))dlg->reject();
  });
  auto original=c->doc().image;
  editor.hotkeyAction();
  CHECK(!editor.series && !editor.nextFrame.isActive() && original==c->doc().image);
  auto w=shot.width();
  c->load({shot,{{Arrow,{w*.43,175},{w*.68,44},QColor("#ffc857"),7}}});c->select(0);
  capture("editor",&editor);
  auto layers=editor.findChild<QListWidget*>("documentLayers");
  CHECK(layers && layers->count()==1 && layers->currentRow()==0);
  c->load({shot,{{Step,{40,40},{40,40},Qt::blue,4},
                 {Step,{90,40},{90,40},Qt::blue,4}}});
  CHECK(layers->count()==2 && layers->item(0)->text()=="Paso 2");
  QSignalSpy picked(c,&Canvas::picked);
  QSignalSpy updates(layers->model(),&QAbstractItemModel::dataChanged);
  for(int i=0;i<100;++i)c->select(i%2);
  CHECK(picked.count()==100 && updates.isEmpty() && layers->currentRow()==0);
  CHECK(c->layer(1,true,false,70,"Ejemplo"));
  CHECK(layers->item(0)->text()=="Ejemplo · 70%" && layers->item(0)->toolTip()==layers->item(0)->text());
  c->reorder(-1);
  CHECK(layers->item(1)->text()=="Ejemplo · 70%" && layers->currentRow()==1);
  c->undo();c->undo();
  CHECK(layers->item(0)->text()=="Paso 2" && layers->currentRow()==-1);
  c->undo(true);
  CHECK(layers->item(0)->text()=="Ejemplo · 70%");
  c->load({shot,{}});
  CHECK(layers->count()==0);
  qInfo()<<"OK selection notifications, layer labels, reordering, undo/redo and replacement";
  qInfo()<<"OK menu, command finder, Studio maximized, return, local drag and drop, editing";
}
