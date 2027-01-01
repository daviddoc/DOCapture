#include "editor.h"
#include "region.h"
#include "studio.h"
#include "texttools.h"
#include "repeat.h"
#include <algorithm>
#include <utility>

void Editor::monitors() {
  lastRect={};
  auto last = screens->currentText();
  screens->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
  screens->setMinimumContentsLength(12);
  screens->clear();
  if(!Capture::portal()) screens->addItems({"Todas las pantallas","Monitor del cursor"});
  for (auto s : qApp->screens())
    screens->addItem(s->name().isEmpty()
                         ? QString("Monitor %1").arg(screens->count())
                         : s->name());
  screens->setCurrentText(last);
}

void Editor::hotkeyAction(){
  if(series){
    if(!qApp->activeModalWidget()){
      stopSeries=true;
      if(!sampling)reviewSeries("Captura detenida.",true);
    }
    return;
  }
  auto kind=Request(qBound(0,Portable::get(cfg,"captureAction",0).toInt(),int(Element)));
  take(kind==Normal?region->isChecked():kind==Popup || kind==Element,false,kind==Popup || kind==Element,kind);
}

void Editor::sampleFrame(){
  if(!series || sampling)return;
  target=lastTarget;
  int backend=lastMode;
  if(lastMode==Capture::Automatic && !lastOutput.isEmpty()){
    target=nullptr;
    for(auto screen:qApp->screens())if(screen->name()==lastOutput)target=screen;
    backend=Capture::Monitor;
  }
  if(!target){reviewSeries("La pantalla ya no está disponible.",false);return;}
  sampling=true;
  cap.grab(target,false,backend);
}

void Editor::reviewSeries(QString reason,bool resume){
  nextFrame.stop();
  for(;;){
    auto choice=ScrollShot::review(*series,reason,resume);
    if(choice==ScrollShot::Continue && resume){
      stopSeries=false;idleFrames=0;
      nextFrame.start(1800);
      return;
    }
    if(choice==ScrollShot::Edit && !confirm()){
      reason="El proyecto sigue abierto. Puedes volver a intentar la edición sin perder la captura.";
      continue;
    }
    auto image=series->image();
    series.reset();
    if(choice!=ScrollShot::Edit && fromTray){cancelSelection();return;}
    busy=false;
    reveal();
    if(choice==ScrollShot::Edit)loadCapture(image,"Captura con desplazamiento");
    else info("Captura cancelada");
    return;
  }
}

void Editor::appendFrame(const QImage &frame){
  auto result=series->append(frame);
  if(!series->count()){
    series.reset();busy=false;reveal();
    info("Selecciona una región de al menos 80 × 96 px y hasta 32 megapíxeles.");return;
  }
  if(++samples>=80 || series->count()>=40 || result==ScrollShot::Limit){
    reviewSeries("Se alcanzó el límite de la serie. Se conservan las capturas válidas.",false);return;
  }
  if(result==ScrollShot::Uncertain || result==ScrollShot::Invalid){
    reviewSeries("No hay una coincidencia fiable. La última toma se ha descartado. Para continuar, vuelve a la zona final de la vista previa y baja menos.",true);return;
  }
  if(result==ScrollShot::Added)idleFrames=0;
  else if(++idleFrames>=3){reviewSeries("Desplazamiento en pausa. Revisa la unión antes de editar.",true);return;}
  nextFrame.start(1600);
}

QByteArray Editor::captureSource() const {
  // An interactive portal may return a different window of the same size.
  if(activeMode==Capture::Interactive || cap.unknownSource)return {};
  QByteArray key;
  QDataStream out(&key,QIODevice::WriteOnly);
  out<<activeMode<<cap.capturedOutput<<cap.directImage<<cap.portalImage;
  if(activeMode==Capture::Automatic || activeMode==Capture::Monitor){
    if(cap.directImage && cap.capturedOutput.isEmpty() && qApp->screens().size()>1)return {};
    if(!cap.directImage && !target)return {};
    if(!cap.directImage)out<<target->name()<<target->geometry();
  }
  for(auto s:qApp->screens())out<<s->name()<<s->serialNumber()<<s->geometry()<<s->devicePixelRatio()<<int(s->orientation());
  return key;
}

void Editor::cancelSelection(){
  busy=false;
  pending=0;
  if(std::exchange(fromTray,false) && trayAvailable())background();
  else {reveal();info("Selección cancelada");}
}

void Editor::deliver(int action, QImage img, QString msg) {
  busy = false;
  bool quiet=std::exchange(fromTray,false) && trayAvailable() &&
             (action==Region::Copy || action==Region::Pin || action==Region::QuickText);
  if(!quiet)reveal();
  auto finish=qScopeGuard([&]{if(quiet && !isVisible())background();});
  if (action == Region::Copy) {
    qApp->clipboard()->setImage(img);
    info("Región copiada");
    archiveCapture(img);
    return;
  }
  if (action == Region::Pin) {
    (new PinWindow(img))->show();
    archiveCapture(img);
    return;
  }
  if (action == Region::QuickText) {
    if (TextTools::quickCopy(this, cfg, img)){
      info("Texto reconocido y copiado al portapapeles");
      archiveCapture(img);
    }
    return;
  }
  if (action == Region::Ocr || action == Region::Lens) {
    archiveCapture(img);
    TextTools::recognize(this, cfg, img, action == Region::Lens);
    return;
  }
  if(action==Region::Save){exportImage(img);return;}
  if (confirm()) loadCapture(img,msg);
}

void Editor::archiveCapture(const QImage &img){
  const auto dir=Portable::captureDirectory();
  if(testingUI || dir.isEmpty() || !cfg.value("capture/autoSave",true).toBool())return;
  QString error;
  auto path=Portable::saveCapture(dir,img,error);
  if(path.isEmpty())QMessageBox::warning(this,"Guardar captura",error+"\nLa imagen sigue disponible en la aplicación.");
  else {
    Portable::remember(cfg,path);
    info("Captura guardada en "+QFileInfo(path).fileName());
  }
}
void Editor::loadCapture(const QImage &img,const QString &msg){
  canvas->load({img, {}});
  if(!msg.isEmpty())info(msg);
  archiveCapture(img);
}

void Editor::showStudio(bool quick){
  if(busy || qApp->activeModalWidget()) return;
  const bool opening=!studio;
  if(!studio){
    cap.stopRapid();
    studio=Studio::create();
    studio->installEventFilter(this);
    studio->setWindowIcon(windowIcon());
    studio->setAttribute(Qt::WA_DeleteOnClose);
    connect(studio,&QDialog::finished,this,[this]{
      studio=nullptr;
      if(std::exchange(studioToTray,false)) background();
      else reveal();
    });
    studio->setScreen(screen());
    auto available=screen()->availableGeometry();
    auto pos=(isVisible()?geometry():available).center()-studio->rect().center();
    pos.setX(qMax(available.left(),qMin(pos.x(),available.right()-studio->width()+1)));
    pos.setY(qMax(available.top(),qMin(pos.y(),available.bottom()-studio->height()+1)));
    studio->move(pos);
    hide();
  }
  if(opening || (studio->isMinimized() && studio->isMaximized()))studio->showMaximized();
  else if(studio->isMinimized()) studio->showNormal();
  else studio->show();
  studio->raise();
  studio->activateWindow();
  if(quick) QTimer::singleShot(0,studio,[this]{if(studio) Studio::quickRecord(studio);});
}

void Editor::reveal() {
  if(studio){
    if(studio->property("canReturn").toBool()) studio->reject();
    else showStudio();
    return;
  }
  if (busy)
    return;
  if (isMaximized())
    showMaximized();
  else
    showNormal();
  raise();
  activateWindow();
}

int Editor::mode() const {
  return waylandMode?waylandMode->currentData().toInt():
    (screens->currentIndex()==0?Capture::Desktop:Capture::Automatic);
}

void Editor::take(bool crop, bool quick, bool desktop, Request kind) {
  if(studio){
    if(!studio->property("canReturn").toBool()){showStudio();return;}
    studio->reject();
    if(studio) return;
  }
  if (busy || QApplication::activeModalWidget())
    return;

  fromTray=isHidden() && trayAvailable();
  busy = true;
  request=kind;
  if(kind==Repeat && (lastRect.isEmpty() || lastSource.isEmpty() || !lastTarget)){
    busy=false;
    reveal();
    info("Selecciona primero una región de un monitor identificado o del escritorio.");
    return;
  }
  afterCrop = crop;
  quickRegion = quick;
  hide();
  int wait=kind==Popup?qMax(3,delay->value()):delay->value();
  // Leave time for the native tray menu to disappear. A visible editor
  // or a window capture still needs the compositor to restore focus.
  int settle=fromTray && !wait && (kind==Normal || kind==Repeat || kind==Element)?120:300;
  QTimer::singleShot(settle + 1000 * wait, this, [this,desktop,kind] {
    if(kind==Repeat){
      target=lastTarget;
      activeMode=lastMode;
      int backend=lastMode;
      if(lastMode==Capture::Automatic && !lastOutput.isEmpty()){
        target=nullptr;
        for(auto s:qApp->screens()) if(s->name()==lastOutput) target=s;
        backend=Capture::Monitor;
      }
      if(!target || lastRect.isEmpty()){
        busy=false;
        reveal();
        info("Ha cambiado la pantalla. Selecciona de nuevo la región.");
        return;
      }
      pending=Region::Edit;
      cap.grab(target,lastCursor,backend);
      return;
    }
    if(kind==ActiveWindow || kind==ChooseWindow){
      cap.grabWindow(kind==ChooseWindow,cursor->isChecked());
      return;
    }
    int i = screens->currentIndex() - (Capture::portal()?0:2);
    auto s =
        i < 0 ? qApp->screenAt(QCursor::pos()) : qApp->screens().value(i);
    target = s ? s : qApp->primaryScreen();
    activeMode=desktop?Capture::Desktop:mode();
    if(kind==Scrolling && activeMode==Capture::Interactive)activeMode=Capture::Standard;
    cap.grab(target,kind!=Scrolling && cursor->isChecked(),activeMode,afterCrop);
  });
}

bool Editor::eventFilter(QObject *obj,QEvent *event) {
  if(studio && obj==studio && event->type()==QEvent::Close)
    studioToTray=studio->property("canReturn").toBool();
  return QMainWindow::eventFilter(obj,event);
}

bool Editor::trayAvailable() const {
  return simulatedTray || (tray && tray->isVisible() && QSystemTrayIcon::isSystemTrayAvailable());
}

void Editor::background(){
  if(trayAvailable()){
    hide();
    if(suspend)QTimer::singleShot(0,this,suspend);
  }
  else showMinimized();
}

void Editor::exitApplication(){
  if(exiting) return;
  if(auto modal=qApp->activeModalWidget()){
    modal->raise();modal->activateWindow();return;
  }
  if(studio){
    if(!studio->property("canReturn").toBool()){
      showStudio();
      QMessageBox::information(studio,"DOCapture Studio","Finaliza la grabación antes de salir.");
      return;
    }
    studio->reject();
    if(studio) return;
  }
  if(dirty && !isVisible()) {show();raise();activateWindow();}
  if(!confirm()) return;
  exiting=true;
  cap.stopRapid();
  recoveryTimer.stop();
  discardSnapshots();
  if(!testingUI)panels->remember();
  cfg.sync();
  if(tray)tray->hide();
  qApp->quit();
}

void Editor::closeEvent(QCloseEvent *e) {
  if(exiting){e->accept();return;}
  e->ignore();
  if(studio){showStudio();return;}
  background();
}
