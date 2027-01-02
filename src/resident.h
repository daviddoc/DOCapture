#pragma once
#include "editor.h"
#include "updates.h"
#include "standby.h"
#include <utility>

inline QByteArray launchCommand(const QStringList &args,bool running){
  for(const auto &name:{"editor","show","studio","record","ocr","region","repeat",
                        "element","menu","scroll","window","active-window","capture","desktop","tray"})
    if(args.contains(QStringLiteral("--")+QLatin1String(name)))
      return QByteArray(name)=="editor"?QByteArray("show"):QByteArray(name);
  return running?"show":"tray";
}

// The tray, native key registration and single-instance server remain available
// without keeping the widget tree or any render surfaces alive.
class Resident final:public QObject {
  // Same 28-unit viewBox as docapture-tray.svg, without starting image
  // decoders and loading editor resources for a single monochrome glyph.
  static QIcon trayGlyph(){
    QIcon result;
    QPainterPath corner;
    corner.moveTo(-11,-5);corner.lineTo(-11,-8);
    corner.arcTo(QRectF(-11,-11,6,6),180,-90);
    corner.lineTo(-5,-11);
    for(int pixels:{16,20,22,24,32,40,48,64,96,128}){
      QPixmap pixmap(pixels,pixels);
      pixmap.fill(Qt::transparent);
      QPainter painter(&pixmap);
      painter.setRenderHint(QPainter::Antialiasing);
      painter.translate(pixels/2.,pixels/2.);
      painter.scale(pixels/28.,pixels/28.);
      painter.setPen(QPen(Qt::white,1.,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
      for(int i=0;i<4;i++){painter.drawPath(corner);painter.rotate(90);}
      painter.drawEllipse(QPointF(),5.,5.);
      painter.end();
      result.addPixmap(pixmap);
    }
    return result;
  }
  Capture keys{this};
  QSystemTrayIcon tray;
  QMenu menu;
  std::unique_ptr<Updates::Manager> updates;
  QAction *endSession=nullptr;
  std::shared_ptr<Recovery> recovery;
  Standby parked;
  std::unique_ptr<Editor> editor;
  QTimer trayPoll;
  int attempts=0;
  bool first=true, simulation=false, dirty=false;
  quint64 savedRevision=0;
  QString restoredFrom,monitor,output,svgPath;
  QDateTime svgModified;
  QByteArray geometry,source;
  QPointer<QScreen> target;
  int mode=Capture::Automatic,tab=0;
  bool cursor=false;
  QRect region;
  QSize imageSize;
  QPoint scroll;
  void release(){
    if(!editor)return;
    auto &e=*editor;
    if(e.exiting || !e.isHidden() || e.busy || e.studio || e.rapidActive ||
       e.canvas->inGesture() || qApp->activeModalWidget())return;
    if(!e.trayAvailable()){e.showMinimized();return;}
    geometry=e.saveGeometry();
    e.panels->remember();
    e.cfg.sync();
    monitor=e.screens->currentText();
    tab=e.tabs->currentIndex();
    scroll={e.viewPort->horizontalScrollBar()->value(),e.viewPort->verticalScrollBar()->value()};
    region=e.lastRect;imageSize=e.lastSize;source=e.lastSource;target=e.lastTarget;
    output=e.lastOutput;cursor=e.lastCursor;mode=e.lastMode;
    dirty=e.dirty;savedRevision=e.savedRevision;restoredFrom=e.restoredFrom;svgPath=e.svgPath;svgModified=e.svgModified;
    if(dirty && e.recoveryTimer.isActive())recovery->snapshot(e.canvas->doc());
    parked.store(*e.canvas);
    e.canvas->selected=-1;
    editor.reset();
    QPixmapCache::clear();
    returnUnusedMemory();
  }
  bool wake(){
    if(editor)return true;
    prepareEditor();
    if(!recovery)recovery=std::make_shared<Recovery>(Portable::recovery());
    editor=std::make_unique<Editor>(false,&keys,recovery);
    auto &e=*editor;
    tray.setToolTip("DOCapture");
    e.tray=&tray;
    if(updates)updates->attach(e.findChild<QPushButton*>("updateIndicator"));
    if(updates)if(auto action=e.findChild<QAction*>("aboutUpdates"))
      connect(action,&QAction::triggered,updates.get(),&Updates::Manager::open);
    e.simulatedTray=simulation;
    e.suspend=[this]{release();};
    connect(&e.cap,&Capture::rapidChanged,this,[this](bool on,QString){endSession->setVisible(on);});
    if(!parked.data)return true;
    if(!parked.restore(*e.canvas)){
      editor.reset();
      QMessageBox::warning(nullptr,"DOCapture","No se pudo recuperar el lienzo. Libera memoria y vuelve a intentarlo.");
      return false;
    }
    e.savedRevision=savedRevision;e.dirty=dirty;e.restoredFrom=restoredFrom;e.svgPath=svgPath;e.svgModified=svgModified;
    e.screens->setCurrentText(monitor);
    e.lastRect=region;e.lastSize=imageSize;e.lastSource=source;e.lastTarget=target;
    e.lastMode=mode;e.lastOutput=output;e.lastCursor=cursor;
    e.restoreGeometry(geometry);
    e.tabs->setCurrentIndex(tab);
    e.aspect->setCurrentIndex(e.canvas->cropRatio);
    e.sync();
    QTimer::singleShot(0,&e,[view=e.viewPort,pos=scroll]{
      view->horizontalScrollBar()->setValue(pos.x());
      view->verticalScrollBar()->setValue(pos.y());
    });
    return true;
  }
public:
  explicit Resident(bool simulate=false):simulation(simulate){
    tray.setIcon(trayGlyph());
    tray.setToolTip("DOCapture");
    auto action=[this](QString text,QByteArray cmd){
      menu.addAction(text,this,[this,cmd]{invoke(cmd);});
    };
    action("Capturar región","region");
    action("Repetir última región","repeat");
    action("Elegir ventana…","window");
    action("Capturar escritorio","desktop");
    auto more=menu.addMenu("Más capturas");
    auto extra=[this,more](QString label,QByteArray command){
      more->addAction(label,this,[this,command]{invoke(command);});
    };
    if(!Capture::portal() || Capture::kdeDirect())extra("Ventana activa","active-window");
    extra("Menú emergente · mínimo 3 s","menu");
    extra("Elemento de interfaz…","element");
    extra("Con desplazamiento…","scroll");
    action("Copiar texto de una región","ocr");

    endSession=menu.addAction("Detener sesión rápida",this,[this]{if(editor)editor->cap.stopRapid();});
    endSession->setVisible(false);
    menu.addSeparator();
    action("Abrir editor","show");
    action("Abrir Studio","studio");
    action("Iniciar grabación…","record");
    if(!Portable::captureDirectory().isEmpty()){
      menu.addSeparator();
      menu.addAction("Abrir carpeta de capturas",this,[]{
        const auto dir=Portable::captureDirectory();
        if(!QDir().mkpath(dir) || !QDesktopServices::openUrl(QUrl::fromLocalFile(dir)))
          QMessageBox::warning(nullptr,"DOCapture","No se pudo abrir la carpeta de capturas.");
      });
    }
    menu.addSeparator();
    if(!simulation){
      updates=std::make_unique<Updates::Manager>(&tray);
      updates->blocked=[this]{
        if(qApp->activeModalWidget())return true;
        if(!editor)return dirty;
        return editor->dirty || editor->busy || editor->studio || editor->rapidActive || editor->canvas->inGesture();
      };
      menu.addAction("Acerca de y actualizaciones…",updates.get(),&Updates::Manager::open);
    }
    menu.addAction("Salir",this,[this]{
      if(!editor && !dirty){tray.hide();qApp->quit();return;}
      if(wake())editor->exitApplication();
    });
    tray.setContextMenu(&menu);
    connect(&tray,&QSystemTrayIcon::activated,this,[this](auto why){
      if(why==QSystemTrayIcon::Trigger || why==QSystemTrayIcon::DoubleClick)
        invoke(editor && editor->studio?"studio":"show");
    });
    if(!simulation)tray.show();
    // Plasma or Explorer may still be starting when launched at login.
    trayPoll.setInterval(500);
    connect(&trayPoll,&QTimer::timeout,this,[this]{
      if(editor || QSystemTrayIcon::isSystemTrayAvailable())trayPoll.stop();
      else if(++attempts>=10){trayPoll.stop();invoke("minimized");}
    });
    connect(&keys,&Capture::triggered,this,[this]{invoke("hotkey");});
    auto invalidate=[this]{region={};target=nullptr;};
    connect(qApp,&QGuiApplication::screenAdded,this,invalidate);
    connect(qApp,&QGuiApplication::screenRemoved,this,invalidate);
  }
  ~Resident()override{tray.hide();tray.setContextMenu(nullptr);}
  void invoke(QByteArray c){
    if(c=="tray"){
      if(editor)return;
      if(simulation)return;
      if(!Capture::portal()){
        QSettings cfg(folder()+"/capture.ini",QSettings::IniFormat);
        if(Portable::get(cfg,"hotkey",true).toBool() &&
           !keys.hotkey(true,qBound(0,Portable::get(cfg,"keyIndex",0).toInt(),4)))
          tray.setToolTip("DOCapture · Atajo ocupado. Revisa las opciones de captura.");
      }
      if(!QSystemTrayIcon::isSystemTrayAvailable() && !trayPoll.isActive()){
        attempts=0;trayPoll.start();
      }
      return;
    }
    trayPoll.stop();
    if(!wake())return;
    auto &e=*editor;
    if(std::exchange(first,false) && e.recover(true))return;
    if(c=="show")e.reveal();
    else if(c=="minimized")e.showMinimized();
    else if(c=="hotkey")e.hotkeyAction();
    else if(c=="studio" || c=="record")e.showStudio(c=="record");
    else if(c=="ocr")e.take(true,true);
    else if(c=="desktop")e.take(false,false,true);
    else if(c=="repeat")e.take(false,false,false,Editor::Repeat);
    else if(c=="scroll"){
      if(e.busy || qApp->activeModalWidget())return;
      auto action=e.findChild<QAction*>("scrollCapture");
      if(action)action->trigger();
      if(e.isHidden() && !e.busy && !e.studio)e.background();
    }
    else if(c=="element")e.take(true,false,true,Editor::Element);
    else if(c=="menu")e.take(true,false,true,Editor::Popup);
    else if(c=="window")e.take(false,false,false,Editor::ChooseWindow);
    else if(c=="active-window")e.take(false,false,false,Editor::ActiveWindow);
    else if(c=="capture" || c=="region")e.take(c=="region");
  }
  Editor *active()const{return editor.get();}
  bool packed()const{return parked.compressed();}
  QSystemTrayIcon *icon(){return &tray;}
};
