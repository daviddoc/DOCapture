#include "editor.h"
#include "updates.h"
#include "paper.h"
#include "profiles.h"
#include "region.h"
#include "studio.h"
#include "texttools.h"
#include "workspace.h"
#include "standby.h"
#include "theme.h"
#include "dialogs.h"
#include "teaching.h"
#include "repeat.h"
#include <algorithm>
#include <utility>

QString folder() { return Portable::config(); }

void prepareEditor(){
  auto &app=*qApp;
  if(app.property("editorPrepared").toBool())return;
  app.setProperty("editorPrepared",true);
  app.setStyle("Fusion");
  QFont ui;
  ui.setFamilies({"Inter","Noto Sans","Segoe UI","DejaVu Sans"});
  app.setFont(ui);
  Theme::apply(QSettings(folder()+"/capture.ini",QSettings::IniFormat).value("appearance/theme",0).toInt());
}

void Editor::fitHeader(){
  // Preserve action names on the home screen and give export priority in the editor.
  const bool empty=canvas->doc().image.isNull();
  for(auto b:centralWidget()->findChildren<QPushButton*>(Qt::FindDirectChildrenOnly)){
    if(!b->property("caption").isValid())continue;
    auto caption=b->property("caption").toString();
    const int glyph=b->property("glyph").toInt();
    const int threshold=glyph==Header::Export?900:glyph==Header::Copy?970:glyph==Header::Text?1030:1120;
    const QString label=empty || width()>=threshold?caption:QString();
    if(b->text()!=label)b->setText(label);
  }
}

void Editor::resizeEvent(QResizeEvent *event) {
  QMainWindow::resizeEvent(event);
  fitHeader();
  if(home->isVisible()){
    homeHint->setMaximumWidth(qMax(260,width()-60));
  }
}

void Editor::dragEnterEvent(QDragEnterEvent *e) {
  const auto files=e->mimeData()->urls();
  if(files.size()==1 && files.first().isLocalFile() && QFileInfo(files.first().toLocalFile()).isFile())
    e->acceptProposedAction();
}

void Editor::dropEvent(QDropEvent *e) {
  auto files=e->mimeData()->urls();
  if(files.size()!=1 || !files.first().isLocalFile())return;
  e->setDropAction(Qt::CopyAction);e->accept();
  open(files.first().toLocalFile());
}

QPushButton *Editor::button(QBoxLayout *row, QString title, Fn fn,
                    QString keys) {
  auto *b = new QPushButton(title);
  b->setSizePolicy(QSizePolicy::Minimum,QSizePolicy::Fixed);
  b->setAccessibleName(title);
  row->addWidget(b);
  connect(b, &QPushButton::clicked, this, fn);
  if (!keys.isEmpty()) {
    b->setProperty("commandKeys",keys);
    auto *k = new QShortcut(QKeySequence(keys), this);
    connect(k, &QShortcut::activated, this, fn);
    b->setToolTip(title + " · " + keys);
  }
  return b;
}

void Editor::info(QString s) {
  if(canvas->doc().image.isNull()){
    homeHint->setText(s);
    homeTimer.start(6000);
  }else statusBar()->showMessage(s,8000);
}

void Editor::syncLayers(const Page &doc){
  QSignalBlocker block(layers);
  // Selection and tool changes do not change the document revision.
  // Never cache temporary geometry or marks from an unfinished gesture.
  if(!canvas->inGesture() && layerRevision!=doc.revision){
    while(layers->count()>doc.marks.size())delete layers->takeItem(layers->count()-1);
    while(layers->count()<doc.marks.size())layers->addItem(QString());
    int n=0,row=layers->count();
    for(const auto &m:doc.marks){
      auto title=names.at(m.type);
      if(m.type==Step && m.visible && m.opacity)title+=" "+doc.label(n++);
      if(m.type==Text || m.type==Bubble)title+=" · "+m.text.left(24);
      if(!m.name.isEmpty())title=m.name;
      if(m.group)title=QString("G%1 · ").arg(m.group)+title;
      if(m.locked)title="Bloqueada · "+title;
      if(!m.visible)title="Oculta · "+title;
      else if(m.opacity!=100)title+=QString(" · %1%").arg(m.opacity);
      auto item=layers->item(--row);
      if(item->text()!=title){
        item->setText(title);
        item->setToolTip(title);
      }
    }
    layerRevision=doc.revision;
  }
  layers->setCurrentRow(canvas->selected<0?-1:int(doc.marks.size())-1-canvas->selected);
}

void Editor::sync() {
  auto &doc = canvas->doc();
  setWindowTitle(QString(dirty ? "* " : "") + "DOCapture " DOCAPTURE_VERSION);
  const bool loaded=!doc.image.isNull();
  if(home->isHidden()!=loaded)fitHeader();
  home->setVisible(!loaded);panels->setVisible(loaded);statusBar()->setVisible(loaded);
  for(auto b:documentButtons)b->setVisible(loaded && b->property("configured").toBool());
  closeImage->setEnabled(loaded);
  undoBtn->setEnabled(canvas->canUndo());
  redoBtn->setEnabled(canvas->canRedo());
  for (int i = 0; i < tools.size(); i++)
    tools[i]->setChecked(canvas->tool == i);
  for(auto &f:families){
    bool active=f.ids.contains(canvas->tool) && cfg.value("toolbar/tool"+QString::number(canvas->tool),true).toBool();
    if(active && f.current!=canvas->tool)choose(f,canvas->tool);
    f.button->setChecked(active);
  }
  color->setIcon(sample(canvas->ink));
  QSignalBlocker strokeSync(stroke),opacitySync(opacity);
  stroke->setValue(canvas->widthPx);
  refreshStyle();
  const Mark *mark=canvas->selected>=0?&doc.marks.at(canvas->selected):nullptr;
  titleEdit->setEnabled(mark && !mark->locked);
  titleEdit->setText(mark?mark->name:QString());
  locked->setEnabled(mark);
  locked->setChecked(mark && mark->locked);
  shown->setEnabled(mark && !mark->locked && mark->type!=Cover);
  shown->setChecked(mark && mark->visible);
  opacity->setVisible(!canvas->multiple() && mark && mark->type!=Cover && mark->type!=Focus);
  opacity->setEnabled(shown->isEnabled() && mark->type!=Focus);
  opacity->setValue(mark?mark->opacity:100);
  if(canvas->multiple()){titleEdit->setEnabled(false);shown->setEnabled(false);locked->setEnabled(false);}
  bool editable=!mark || canvas->movable(canvas->selected);
  styles->setEnabled(editable);
  stroke->setEnabled(editable);
  color->setEnabled(editable);
  syncLayers(doc);
  if (!doc.image.isNull())
    statusBar()->showMessage(
        QString(doc.marks.size()==1?"%1 × %2 px    ·    %3 objeto    ·    %4":"%1 × %2 px    ·    %3 objetos    ·    %4")
            .arg(doc.image.width())
            .arg(doc.image.height())
            .arg(doc.marks.size())
            .arg(names[canvas->tool]));
}

QIcon Editor::brandIcon(QString name){
  QIcon result;
  for(int n:{16,20,22,24,32,40,48,64,96,128,256})
    result.addFile(QString(":/ui/brand/%1%2.png").arg(name).arg(n),QSize(n,n));
  return result;
}

Editor::Editor(bool testing, Capture *keysOwner,std::shared_ptr<Recovery> shared)
  :recoveryOwner(shared?shared:std::make_shared<Recovery>(Portable::recovery())),recovery(*recoveryOwner) {
  testingUI=testing;
  resize(1120, 730);
  setMinimumSize(780, 520);
  qApp->setWindowIcon(brandIcon("app"));
  auto root = new QWidget;
  setCentralWidget(root);
  auto v = new QVBoxLayout(root);
  auto top = new ActionBar;
  setAcceptDrops(true);
  v->setContentsMargins(8,7,8,7);v->setSpacing(7);
  top->setSpacing(4);v->addLayout(top);
  auto menuButton=new QPushButton;
  menuButton->setObjectName("flat");menuButton->setProperty("permanent",true);
  menuButton->setAccessibleName("Menú principal");menuButton->setToolTip("Menú principal · F10");
  Header::decorate(menuButton,Header::Menu);top->addWidget(menuButton);
  auto showMenu=[this,menuButton]{mainMenu->popup(menuButton->mapToGlobal(QPoint(0,menuButton->height()+4)));};
  connect(menuButton,&QPushButton::clicked,this,showMenu);
  connect(new QShortcut(QKeySequence("F10"),this),&QShortcut::activated,this,showMenu);
  auto file=mainMenu->addMenu("&Archivo");
  auto captures=file->addMenu("&Modos de captura");
  auto edit=mainMenu->addMenu("&Edición");
  auto image=mainMenu->addMenu("&Imagen");
  auto layer=mainMenu->addMenu("Ca&pas");
  auto textMenu=mainMenu->addMenu("&Texto y OCR");
  auto view=mainMenu->addMenu("&Ver");
  auto options=new QDialog(this);
  options->setWindowTitle("Opciones de captura");
  options->setMinimumWidth(330);
  auto studioKey=new QShortcut(QKeySequence("Ctrl+Shift+R"),this);
  connect(studioKey,&QShortcut::activated,this,[this]{showStudio();});
  auto capture=button(top,"Capturar",[this]{ take(region->isChecked()); },"Ctrl+N");
  capture->setObjectName("primary");Header::decorate(capture,Header::Scan);
  auto selectArea=captures->addAction("Seleccionar región…",QKeySequence("Ctrl+Shift+N"),this,[this]{take(true);});
  selectArea->setObjectName("selectRegion");
  auto repeatArea=captures->addAction("Repetir última región",QKeySequence("Ctrl+Shift+E"),this,[this]{take(true,false,false,Repeat);});
  auto scrollArea=captures->addAction("Con desplazamiento…",this,[this]{
    if(busy)return;
    QMessageBox start(QMessageBox::Information,"Captura con desplazamiento",
      "Selecciona la zona del documento y pulsa Iniciar desplazamiento.\n\n"
      "Baja poco a poco con la rueda. Deja visible al menos la mitad de la imagen anterior y espera unos 2 segundos entre movimientos.\n\n"
      "Detente unos 5 segundos para revisar el resultado. Puedes continuar desde la vista previa.",
      QMessageBox::Cancel,this);
    auto go=start.addButton("Seleccionar región",QMessageBox::AcceptRole);
    start.setDefaultButton(go);
    start.exec();
    if(start.clickedButton()==go)take(true,false,false,Scrolling);
  });
  scrollArea->setObjectName("scrollCapture");
  captures->addAction("Todas las pantallas",this,[this]{take(false,false,true);});
  captures->addSeparator();
  if(!Capture::portal() || Capture::kdeDirect())
    captures->addAction("Ventana activa",this,[this]{take(false,false,false,ActiveWindow);});
  captures->addAction(Capture::portal() && !Capture::kdeDirect()?"Selector del sistema…":"Elegir ventana…",this,[this]{take(false,false,false,ChooseWindow);});
  captures->addAction("Menú emergente · mínimo 3 s",this,[this]{take(true,false,true,Popup);});
  captures->addAction("Elemento de interfaz…",this,[this]{take(true,false,true,Element);});
  captures->addSeparator();
  auto captureSettings=captures->addAction("Opciones de captura…",options,&QDialog::exec);
  auto arrow=button(top,"Modos de captura",[captures,capture]{
    captures->popup(capture->mapToGlobal(QPoint(0,capture->height())));
  });
  arrow->setText({});
  arrow->setToolTip("Modos y opciones de captura");
  capture->setToolTip("Capturar con los ajustes actuales · Ctrl+N");
  arrow->setIcon(QIcon(":/ui/down.xpm"));
  auto flat=[](QPushButton *b){b->setObjectName("flat");return b;};
  flat(arrow);
  arrow->setObjectName("captureOptions");
  Header::decorate(arrow,Header::Chevron);
  Header::decorate(flat(button(top,"Abrir",[this]{open();},"Ctrl+O")),Header::Folder,true);
  file->addAction("Abrir PDF…",QKeySequence("Ctrl+Shift+O"),this,[this]{openPdf();});
  if(!Portable::root().isEmpty()){
    auto recent=file->addMenu("Recientes de la carpeta portable");
    connect(recent,&QMenu::aboutToShow,this,[this,recent]{
      recent->clear();
      for(const auto &name:cfg.value("portable/recent").toStringList().mid(0,8)){
        auto path=Portable::resolve(Portable::root(),name);
        if(path.isEmpty())continue;
        auto label=QDir::toNativeSeparators(name);
        recent->addAction(label.replace("&","&&"),this,[this,name]{
          auto current=Portable::resolve(Portable::root(),name);
          if(!current.isEmpty())open(current);
          else info("El archivo ya no está disponible.");
        });
      }
      if(recent->isEmpty())recent->addAction("Sin documentos recientes")->setEnabled(false);
      else {
        recent->addSeparator();
        recent->addAction("Borrar historial",this,[this]{cfg.remove("portable/recent");});
      }
    });
    file->addAction("Abrir carpeta portable",this,[]{
      QDesktopServices::openUrl(QUrl::fromLocalFile(Portable::root()));
    });
  }
  closeImage=file->addAction("Cerrar imagen",QKeySequence("Ctrl+W"),this,[this]{
    if(busy || canvas->inGesture() || canvas->doc().image.isNull() || !confirm())return;
    canvas->load({});
    savedRevision=canvas->doc().revision;
    dirty=false;
    sync();
    canvas->setFocus();
    info("Imagen cerrada");
    returnUnusedMemory();
  });
  closeImage->setEnabled(false);
  file->addSeparator();
  file->addAction("Preferencias…",QKeySequence("Ctrl+,"),this,[this]{settingsDialog();});
  auto paste=edit->addAction("Pegar imagen",QKeySequence("Ctrl+V"),this,[this]{
    auto im=qApp->clipboard()->image();
    if(im.isNull()){info("El portapapeles no contiene una imagen. Copia una imagen o pulsa Abrir.");return;}
    if(confirm()) canvas->load({im,{}});
  });
  auto pasteBtn=Header::decorate(flat(button(top,"Pegar",[paste]{paste->trigger();})),Header::Paste,true);
  pasteBtn->setToolTip("Pegar imagen · Ctrl+V");
  undoBtn=flat(button(top,"Deshacer",[this]{canvas->undo();},"Ctrl+Z"));
  redoBtn=flat(button(top,"Rehacer",[this]{canvas->undo(true);},"Ctrl+Shift+Z"));
  undoBtn->setText({});redoBtn->setText({});
  undoBtn->setIcon(toolIcon(20));redoBtn->setIcon(toolIcon(21));
  auto search=new Header::Finder;
  search->setProperty("permanent",true);
  connect(search,&QPushButton::clicked,this,[this]{paletteDialog();});
  top->addStretch(1);top->addWidget(search,8);top->addStretch(1);
  auto lens=Header::decorate(flat(button(top,"Lens",[this]{if(readyForOutput())TextTools::recognize(this,cfg,canvas->renderImage(),true);})),Header::Text,true);
  lens->setToolTip("Seleccionar texto con Lens · Ctrl+Mayús+T");

  auto copyBtn=flat(button(top,"Copiar",[this]{copyImage();},"Ctrl+C"));
  file->addAction("Guardar proyecto SVG",QKeySequence("Ctrl+S"),this,[this]{save(true);});
  Header::decorate(copyBtn,Header::Copy,true);
  file->addAction("Guardar como…",this,[this]{save(true,false,true);})->setObjectName("saveSvgAs");
  auto flatCopy=file->addAction("Guardar copia aplanada en PNG…",this,[this]{save(true,true);});
  flatCopy->setObjectName("flattenedProject");
  flatCopy->setToolTip("Guarda únicamente la imagen visible en un PNG nuevo. No conserva las capas originales.");
  auto exportBtn=Header::decorate(button(top,"Exportar…",[this]{save(false);},"Ctrl+Shift+S"),Header::Export,true);
  exportBtn->setToolTip("Exportar imagen o PDF · Ctrl+Mayús+S");
  exportBtn->setAccessibleDescription("Crea una copia para compartir. Ctrl+S guarda el proyecto editable con los originales.");
  copyBtn->setToolTip("Copiar imagen con anotaciones · Ctrl+C");
  documentButtons={undoBtn,redoBtn,lens,copyBtn,exportBtn};
  auto separator=new QFrame;separator->setFixedSize(1,24);separator->setStyleSheet("background:#536178");
  top->addSpacing(5);top->addWidget(separator);top->addSpacing(5);
  auto studioButton=Workspace::navigation(false,[this]{showStudio();});
  studioButton->setProperty("permanent",true);top->addWidget(studioButton);
  for(int i=0;i<top->count();++i)if(auto w=top->itemAt(i)->widget()){
    if(w==separator)continue;
    w->setFixedHeight(qMax(40,fontMetrics().height()+14));
    w->setCursor(Qt::PointingHandCursor);
  }
  image->addAction("Añadir imágenes…",QKeySequence("Ctrl+I"),this,[this]{combine();});
  image->addAction("Preparar documento…",this,[this]{
    const auto &doc=canvas->doc();
    if(doc.image.isNull()){info("Abre una imagen para preparar un documento.");return;}
    if(canvas->inGesture() || busy)return;
    const auto revision=doc.revision;
    const bool layers=!doc.marks.isEmpty() || doc.margin!=0;
    auto source=layers || doc.brightness || doc.contrast || doc.saturation
      ?canvas->renderImage():doc.image;
    auto result=Paper::edit(this,source,layers,[this](const QImage &im){return exportImage(im);});
    if(result.isNull())return;
    if(revision!=canvas->doc().revision){info("El documento cambió. Vuelve a abrir la preparación.");return;}
    canvas->applyDocument(result);
    info("Documento preparado. Ctrl + Z recupera el original.");
  });
  image->addAction("Ajustes de color…",this,[this]{colorDialog();});
  image->addAction("Marco…",this,[this]{frameDialog();});
  edit->addAction("Numeración…",this,[this]{numbers();});
  layer->addAction("Duplicar",QKeySequence("Ctrl+D"),canvas,&Canvas::duplicate);
  layer->addAction("Subir",this,[this]{canvas->reorder(1);});
  layer->addAction("Bajar",this,[this]{canvas->reorder(-1);});
  layer->addAction("Organizar…",QKeySequence("Ctrl+Shift+G"),this,[this]{arrangeDialog();});
  for(auto key:{Qt::Key_Left,Qt::Key_Right,Qt::Key_Up,Qt::Key_Down})
    for(int step:{1,10}){
      auto shortcut=new QShortcut(QKeySequence(QKeyCombination(step==10?Qt::ShiftModifier:Qt::NoModifier,key)),canvas);
      shortcut->setContext(Qt::WidgetShortcut);
      connect(shortcut,&QShortcut::activated,canvas,[this,key,step]{
        canvas->nudge(QPointF((key==Qt::Key_Right)-(key==Qt::Key_Left),
                              (key==Qt::Key_Down)-(key==Qt::Key_Up))*step);
      });
    }

  auto left = new QVBoxLayout;
  auto rail = new QWidget;
  rail->setLayout(left);
  left->setContentsMargins(0, 0, 3, 0);
  left->setSpacing(1);
  toolArea->setWidget(rail);
  toolArea->setWidgetResizable(true);
  toolArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);

  canvas->widthPx = qBound(1, cfg.value("width", 6).toInt(), 36);
  canvas->defaults[TutorialMark]=qBound(0,cfg.value("tutorial/symbol",0).toInt(),9);
  auto lineStyle=qBound(0,cfg.value("tutorial/line",0).toInt(),386);
  canvas->defaults[StrokeMark]=(lineStyle<13 || lineStyle%16<3)?lineStyle:0;
  for (int t : {Arrow, Step, Box, Lens, Picture,Text,Bubble,Focus,Mosaic,Blur})
    canvas->defaults[t] =
        qBound(0, cfg.value(QString("style/%1").arg(t==Picture?15:t), 0).toInt(),
               (t==Step || t==Text) ? 2 : t==Bubble ? 4 : t==Arrow ? 7 : (t==Focus || t==Mosaic || t==Blur)?1:3);
  for (int i = 0; i < Picture; i++) {
    if(i==Arrow || i==Cover || i==Mosaic){
      auto rule=new QFrame;
      rules<<rule;rule->setFixedHeight(1);
      rule->setStyleSheet("background:#364152;margin:0 6px");
      left->addSpacing(5);left->addWidget(rule);left->addSpacing(5);
    }
    auto b = button(left, names[i], [this, i] {tabs->setCurrentIndex(0);canvas->use(i);canvas->setFocus();});
    b->setCheckable(true);
    b->setIcon(toolIcon(i));
    b->setIconSize(QSize(20, 20));
    b->setStyleSheet("text-align:left;padding-left:9px");
    b->setToolTip(names[i]);
    b->setAccessibleName(names[i]);
    auto key=new QShortcut(canvas);
    key->setContext(Qt::WidgetShortcut);
    connect(key,&QShortcut::activated,b,&QPushButton::click);
    toolKeys<<key;
    tools << b;
  }
  installFamilies(left);
  left->addStretch();
  removeButton=button(left, "Eliminar", [this] { canvas->erase(); }, "Delete");
  applyAppearance();
  auto scroll=viewPort=new CanvasView(canvas);
  scroll->setMinimumWidth(210);
  auto right = new QWidget;
  auto inspector = new QVBoxLayout(right);
  inspector->setContentsMargins(2,0,3,2);
  inspector->setSpacing(6);
  auto rightScroll = new QScrollArea;
  rightScroll->setObjectName("inspector");
  rightScroll->setWidgetResizable(true);
  rightScroll->setWidget(right);

  inspector->addWidget(tabs);
  auto tab=[this](QString name){
    auto w=new QWidget;
    auto col=new QVBoxLayout(w);
    col->setContentsMargins(12,14,12,10);
    col->setSpacing(10);
    tabs->addTab(w,name);
    return col;
  };
  if(!Portable::captureDirectory().isEmpty()){
    file->addAction("Abrir carpeta de capturas",this,[this]{
      const auto dir=Portable::captureDirectory();
      if(QDir().mkpath(dir))QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
      else info("No se pudo crear la carpeta de capturas.");
    });
  }
  auto grabRoot=Dialogs::root(*options,"Opciones de captura",435,430);
  auto grabScroll=new QScrollArea;
  grabRoot->addWidget(grabScroll,1);
  auto box=Dialogs::scroll(grabScroll);
  if(!Portable::captureDirectory().isEmpty()){
    auto archive=new QCheckBox("Guardar capturas confirmadas en captures");
    archive->setChecked(cfg.value("capture/autoSave",true).toBool());
    archive->setToolTip("Guarda el original PNG antes de editar. Desactiva esta opción para capturas sensibles.");
    box->addWidget(archive);
    auto privacy=new QLabel("El PNG conserva la imagen original, incluso si después ocultas datos en el editor.");
    privacy->setWordWrap(true);
    privacy->setVisible(archive->isChecked());
    connect(archive,&QCheckBox::toggled,privacy,&QWidget::setVisible);
    box->addWidget(privacy);
    connect(archive,&QCheckBox::toggled,this,[this](bool on){cfg.setValue("capture/autoSave",on);});
  }
  monitors();
  screens->setVisible(!Capture::portal());
  box->addWidget(screens);
  if(Capture::portal()){
    cursor->setParent(screens->parentWidget());
    bool native=Capture::kdeDirect();
    waylandMode=new QComboBox;
    waylandMode->setAccessibleName("Motor de captura en Wayland");
    waylandMode->addItem("Todas las pantallas",Capture::Desktop);
    waylandMode->addItem(native?"Auto · monitor activo":"Auto · escritorio",Capture::Automatic);
    if(native) {

      waylandMode->addItem("KWin · elegir monitor",Capture::Monitor);
    }
    waylandMode->addItem("Portal · escritorio",Capture::Standard);
    waylandMode->addItem("Selector del sistema",Capture::Interactive);
    waylandMode->addItem("Sesión rápida",Capture::Quick);
    box->addWidget(waylandMode);
    auto stop=new QPushButton("Detener sesión rápida");
    stop->setStyleSheet("background:#843942;color:white");
    statusBar()->addPermanentWidget(stop);
    stop->hide();
    connect(stop,&QPushButton::clicked,&cap,&Capture::stopRapid);
    connect(&cap,&Capture::rapidChanged,this,[this,stop](bool active,QString message){
      rapidActive=active;
      stop->setVisible(active);
      if(!active){
        lastRect={};
        if(!busy && !studio && isHidden() && suspend)QTimer::singleShot(0,this,suspend);
      }
      info(message);
    });
    auto hint=new QLabel;
    hint->setWordWrap(true);
    hint->setObjectName("hint");
    box->addWidget(hint);
    auto updateMode=[this,hint,native]{
      int mode=waylandMode->currentData().toInt();
      bool direct=native && (mode==Capture::Automatic || mode==Capture::Desktop || mode==Capture::Monitor);
      screens->setVisible(mode==Capture::Monitor);
      cursor->setHidden(!direct);
      hint->setText(mode==Capture::Quick ?
        "Comparte una fuente hasta que la detengas o pasen 15 min sin capturar." :
        mode==Capture::Interactive ? "El sistema gestiona el selector y el cursor." :
        direct ? "KWin si está autorizado. El portal puede pedir permiso." :
        "El portal puede incluir todos los monitores y pedir permiso.");
    };
    int saved=Portable::get(cfg,"linuxCapture",Capture::Desktop).toInt();
    waylandMode->setCurrentIndex(qMax(0,waylandMode->findData(saved==Capture::Quick?Capture::Desktop:saved)));
    updateMode();
    connect(waylandMode,&QComboBox::currentIndexChanged,this,[this,updateMode]{
      cap.stopRapid();
      lastRect={};
      int mode=waylandMode->currentData().toInt();
      if(mode!=Capture::Quick) Portable::put(cfg,"linuxCapture",mode);
      updateMode();
    });
    connect(screens,&QComboBox::currentIndexChanged,this,[this]{lastRect={};});
  }
  connect(qApp, &QGuiApplication::screenAdded, this, [this] { monitors(); });
  connect(qApp, &QGuiApplication::screenRemoved, this,
          [this] { monitors(); });
  delay->setAccessibleName("Retardo de captura");
  delay->setRange(0, 60);
  delay->setPrefix("Retardo   ");
  delay->setSuffix(" s");
  delay->setValue(cfg.value("delay", 0).toInt());
  box->addWidget(delay);
  connect(delay, &QSpinBox::valueChanged, this,
          [this](int v) { cfg.setValue("delay", v); });
  for (auto pair : {qMakePair(cursor, QString("cursor")),
                    qMakePair(region, QString("region")),
                    qMakePair(shortcut, QString("hotkey"))}) {
    box->addWidget(pair.first);
    pair.first->setChecked(
        Portable::get(cfg,pair.second, pair.first != cursor).toBool());
    connect(pair.first, &QCheckBox::toggled, this,
            [this, pair](bool v) { Portable::put(cfg,pair.second, v); });
  }
  auto keys = new QComboBox;
  keys->addItems({"Ctrl + Mayús + 7", "Impr Pant", "Ctrl + Impr Pant",
                  "Mayús + Impr Pant", "Ctrl + Alt + C"});
  keys->setCurrentIndex(qBound(0, Portable::get(cfg,"keyIndex", 0).toInt(), 4));
  box->addWidget(keys);
  if(!Capture::portal()){
    auto operation=new QComboBox;
    operation->setAccessibleName("Acción del atajo global");
    operation->addItems({"Captura habitual","Repetir última región","Ventana activa","Elegir ventana","Menú emergente","Elemento de interfaz"});
    operation->setCurrentIndex(qBound(0,Portable::get(cfg,"captureAction",0).toInt(),int(Element)));
    connect(operation,&QComboBox::currentIndexChanged,this,[this](int i){Portable::put(cfg,"captureAction",i);});
    box->addWidget(operation);
  }
  refresh = new QCheckBox("Recapturar al confirmar");
  refresh->setToolTip("Al aceptar la región se oculta el selector y se toma "
                      "otra imagen tras 250 ms.");
  refresh->setChecked(cfg.value("refresh", false).toBool());
  connect(refresh, &QCheckBox::toggled, this,
          [this](bool on) { cfg.setValue("refresh", on); });
  box->addWidget(refresh);
  if (Capture::portal()) {
    keys->hide();
    refresh->hide();
    shortcut->hide();
    box->addWidget(Dialogs::label("Atajos del escritorio","subhead"));
    box->addWidget(Dialogs::label("Elige una acción y pega el comando en los ajustes de atajos de tu escritorio. Si mueves el ejecutable, actualiza el comando."));
    auto commands=new QComboBox;
    commands->setAccessibleName("Acción para el atajo del escritorio");
    commands->addItem("Capturar región","--region");
    commands->addItem("Repetir última región","--repeat");
    commands->addItem("Elegir ventana","--window");
    if(Capture::kdeDirect())commands->addItem("Ventana activa","--active-window");
    commands->addItem("Todas las pantallas","--desktop");
    commands->addItem("Menú emergente","--menu");
    commands->addItem("Elemento de interfaz","--element");
    commands->addItem("Con desplazamiento","--scroll");
    commands->addItem("Copiar texto de una región","--ocr");
    box->addWidget(commands);
    auto command=new QLineEdit;
    command->setReadOnly(true);
    command->setAccessibleName("Comando de captura");
    auto copyCommand=new QPushButton("Copiar comando");
    auto refreshCommand=[commands,command,copyCommand]{
      auto path=QCoreApplication::applicationFilePath();
      path.replace("'","'\\''");
      command->setText("'"+path+"' "+commands->currentData().toString());
      command->setToolTip(command->text());
      copyCommand->setText("Copiar comando");
    };
    connect(commands,&QComboBox::currentIndexChanged,command,refreshCommand);
    refreshCommand();
    connect(copyCommand,&QPushButton::clicked,this,[command,copyCommand]{
      qApp->clipboard()->setText(command->text());
      copyCommand->setText("Comando copiado");
    });
    box->addWidget(command);
    box->addWidget(copyCommand);
#ifdef Q_OS_LINUX
    if(qEnvironmentVariable("XDG_CURRENT_DESKTOP").contains("KDE",Qt::CaseInsensitive)){
      auto install=new QPushButton("Registrar lanzador en Plasma…");
      box->addWidget(install);
      connect(install,&QPushButton::clicked,options,[options,install]{
        if(QMessageBox::question(options,"Integración con Plasma",
          "Se crearán o reemplazarán el lanzador y el icono de DOCapture en la carpeta de datos de tu usuario. Si mueves el programa, vuelve a registrarlo. ¿Continuar?",
          QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
        auto job=new QProcess(install);
        install->setEnabled(false);
        auto done=[install,job](bool ok){
          install->setEnabled(true);
          install->setText(ok?"Lanzador registrado · Actualizar…":"Error al registrar · Reintentar…");
          job->deleteLater();
        };
        connect(job,&QProcess::finished,install,[done](int code,QProcess::ExitStatus status){done(code==0 && status==QProcess::NormalExit);});
        connect(job,&QProcess::errorOccurred,install,[done](QProcess::ProcessError e){if(e==QProcess::FailedToStart)done(false);});
        job->start(QCoreApplication::applicationFilePath(),QStringList{"--install-desktop"});
      });
    }
#endif
  }
  box->addStretch();
  button(grabRoot,"Listo",[options]{options->accept();})->setObjectName("primary");
  box=tab("Propiedades");
  title->setStyleSheet("font-weight:bold;font-size:16px;padding-bottom:4px");
  box->addWidget(title);
  aspect->addItems({"Recorte libre","Cuadrado  1:1","Panorámico  16:9","Clásico  4:3"});
  aspect->setAccessibleName("Proporción de recorte");
  box->addWidget(aspect);
  connect(aspect,&QComboBox::activated,this,[this](int n){canvas->cropRatio=n;});
  auto shapes=new QHBoxLayout;
  shapes->addWidget(outline);shapes->addWidget(filled);
  box->addLayout(shapes);
  connect(outline,&QCheckBox::clicked,this,[this](bool on){canvas->shapeStyle(currentFill(),on);});
  connect(filled,&QCheckBox::clicked,this,[this](bool on){
    QColor fill;
    if(on){fill=canvas->ink;fill.setAlpha(96);}
    canvas->shapeStyle(fill,outline->isChecked());
  });
  auto style = new QHBoxLayout;
  box->addLayout(style);
  color = button(style, "Color", [this] {
    auto c = QColorDialog::getColor(canvas->ink, this);
    if (c.isValid()) {
      canvas->style(c, stroke->value());
      sync();
    }
  });
  stroke->setAccessibleName("Grosor");
  stroke->setRange(1, 36);
  stroke->setSuffix(" px");
  fillButton=button(style,"Relleno",[this]{
    auto c=QColorDialog::getColor(currentFill(),this,"Relleno",QColorDialog::ShowAlphaChannel);
    if(c.isValid()) canvas->shapeStyle(c,outline->isChecked());
  });
  box->addWidget(stroke);
  fontSize->setRange(6,180);
  fontSize->setPrefix("Texto  ");
  fontSize->setSuffix(" px");
  fontSize->setAccessibleName("Tamaño del texto");
  fontSize->setKeyboardTracking(false);
  box->addWidget(fontSize);
  connect(fontSize,&QSpinBox::valueChanged,canvas,&Canvas::bubbleFont);
  stroke->setKeyboardTracking(false);
  connect(stroke, &QSpinBox::valueChanged, this, [this] {
    if (stroke->value() != canvas->widthPx)
      canvas->style(canvas->ink, stroke->value());
  });
  styles->setAccessibleName("Estilo de anotación");
  box->addWidget(styles);
  for(auto end:{firstEnd,lastEnd}){
    QString title=end==firstEnd?"Inicio":"Final";
    end->setAccessibleName(title+" de línea");
    for(auto name:Teaching::ends)end->addItem(title+" · "+name);
    box->addWidget(end);
    connect(end,&QComboBox::activated,this,[this]{
      int style=styles->currentIndex()+16*firstEnd->currentIndex()+80*lastEnd->currentIndex();
      cfg.setValue("tutorial/line",style);
      canvas->variant(StrokeMark,style);
    });
  }
  box->addWidget(keysButton);
  connect(keysButton,&QPushButton::clicked,this,[this]{
    int i=canvas->selected;
    bool ok=false;
    auto keys=QInputDialog::getText(this,"Teclas","Combinación que aparecerá en la imagen",QLineEdit::Normal,
      i<0?canvas->keyLabel:canvas->doc().marks.at(i).text,&ok);
    if(ok){canvas->changeKeys(keys);refreshStyle();}
  });
  stepOptions=button(box,"Numeración…",[this]{numbers();});
  rotation->setRange(-360,360);
  rotation->setPrefix("Rotación   ");rotation->setSuffix("°");
  rotation->setAccessibleName("Rotación");
  rotation->setKeyboardTracking(false);
  box->addWidget(rotation);
  connect(rotation,&QSpinBox::valueChanged,canvas,&Canvas::rotateMark);
  box->addWidget(opacity);
  auto menu=new QMenu(favorite);
  favorite->setMenu(menu);
  connect(menu,&QMenu::aboutToShow,this,[this,menu]{stylesMenu(menu);});
  connect(canvas,&Canvas::contextRequested,this,&Editor::contextAt);
  connect(shadeButton,&QPushButton::clicked,this,[this]{shadowDialog();});
  connect(textButton,&QPushButton::clicked,canvas,&Canvas::editText);
  box->addWidget(textButton);
  box->addWidget(shadeButton);
  box->addWidget(favorite);
  box->addWidget(organizeSet);
  auto operations=new QMenu(organizeSet);
  organizeSet->setMenu(operations);
  QStringList ops={"Izquierda","Centro horizontal","Derecha","Arriba","Centro vertical","Abajo","Distribuir horizontalmente","Distribuir verticalmente","Agrupar para mover"};
  for(int j=0;j<ops.size();++j){
    if(j==3 || j==6 || j==8) operations->addSeparator();
    operations->addAction(ops[j],this,[this,j]{
      if(!canvas->arrange(canvas->selection(),j)) info("Para distribuir, selecciona tres objetos con espacio suficiente.");
    });
  }
  propertyHint->setTextFormat(Qt::PlainText);
  propertyHint->setWordWrap(true);
  box->addWidget(propertyHint);
  propertyHint->setObjectName("hint");
  connect(styles, &QComboBox::activated, this, [this](int value) {
    int i = canvas->selected,
        t = i >= 0 ? canvas->doc().marks.at(i).type : canvas->tool;
    if(t==StrokeMark && value<3)value+=16*firstEnd->currentIndex()+80*lastEnd->currentIndex();
    cfg.setValue(t==TutorialMark?"tutorial/symbol":t==StrokeMark?"tutorial/line":
      QString("style/%1").arg(t==Picture?15:t),value);
    canvas->variant(t, value);refreshStyle();
  });
  box->addStretch();
  box=tab("Capas");
  layers->setMinimumHeight(100);
  layers->setObjectName("documentLayers");
  layers->setAccessibleName("Capas");
  box->addWidget(layers, 1);
  connect(layers, &QListWidget::currentRowChanged, this, [this](int r) {
    if (r >= 0)
      canvas->select(canvas->doc().marks.size() - 1 - r);
  });
  titleEdit->setMaxLength(64);
  titleEdit->setPlaceholderText("Nombre de la capa");
  box->addWidget(titleEdit);
  auto flags=new QHBoxLayout;
  box->addLayout(flags);
  flags->addWidget(shown);
  flags->addWidget(locked);
  opacity->setAccessibleName("Opacidad");
  opacity->setRange(0,100);
  opacity->setPrefix("Opacidad   ");
  opacity->setSuffix(" %");
  for(auto c:{shown,locked})
    connect(c,&QCheckBox::clicked,this,[this]{applyLayer();});
  opacity->setKeyboardTracking(false);
  connect(opacity,&QSpinBox::valueChanged,this,[this]{applyLayer();});
  connect(titleEdit,&QLineEdit::editingFinished,this,[this]{applyLayer();});
  auto organize=new QHBoxLayout;
  box->addLayout(organize);
  button(organize,"Organizar",[this]{arrangeDialog();});
  button(organize,"Duplicar",[this]{canvas->duplicate();});
  textMenu->addAction("Seleccionar texto con Lens",QKeySequence("Ctrl+Shift+T"),this,[this]{
    if(readyForOutput())TextTools::recognize(this,cfg,canvas->renderImage(),true);
  });
  textMenu->addAction("Reconocer imagen…",this,[this]{if(readyForOutput())TextTools::recognize(this,cfg,canvas->renderImage());});
  textMenu->addAction("Copiar texto",QKeySequence("Ctrl+Shift+Y"),this,[this]{
    if(readyForOutput() && TextTools::quickCopy(this,cfg,canvas->renderImage())) info("Texto copiado");
  });
  textMenu->addAction("Leer portapapeles",QKeySequence("Ctrl+Shift+V"),this,[this]{TextTools::clipboard(this,cfg);});
  textMenu->addSeparator();
  textMenu->addAction("Extraer texto de PDF…",this,[this]{TextTools::pdf(this,cfg);});
  textMenu->addAction("Exportar PDF buscable…",this,[this]{
    if(!readyForOutput())return;
    auto im=canvas->renderImage();
    if(!im.isNull())TextTools::searchable(this,cfg,{},1,[&](int){return im;});
    else info("No se pudo preparar la imagen para exportarla.");
  });
  textMenu->addAction("Modelos e idiomas…",this,[this]{TextTools::models(this,cfg);});
  textMenu->addAction("Motores…",this,[this]{TextTools::engines(this,cfg);});
  right->ensurePolished();
  QComboBox styleMeasure(right);
  styleMeasure.hide();
  styleMeasure.addItems({"Curva de dos controles","Redondeado y sombra","Panorámico  16:9"});
  styleMeasure.ensurePolished();
  rightScroll->setMinimumWidth(std::max({264, right->minimumSizeHint().width()+26,
    styleMeasure.minimumSizeHint().width()+42,
    fontMetrics().horizontalAdvance("Curva de dos controles")+112,
    fontMetrics().horizontalAdvance("TrazoRelleno   100 %")+96}));
  panels=new EditorPanels(cfg,toolArea,scroll,rightScroll);
  home->setObjectName("home");
  auto landing=new QVBoxLayout(home);
  landing->setSpacing(0);landing->addStretch(5);
  auto heading=new QLabel("¿Qué quieres capturar?");
  heading->setObjectName("welcome");landing->addWidget(heading,0,Qt::AlignCenter);
  landing->addSpacing(26);
  auto modes=new QHBoxLayout;
  modes->addStretch();modes->setSpacing(14);
  auto choice=[&](int mode,QString label,QString tip,Fn fn){
    auto b=new Header::Choice(mode,label);
    b->setToolTip(tip);b->setAccessibleDescription(tip);modes->addWidget(b);
    connect(b,&QAbstractButton::clicked,this,fn);
  };
  choice(0,"Región","Delimitar una zona · Ctrl+Mayús+N",[selectArea]{selectArea->trigger();});
  choice(1,"Ventana","Elegir una ventana o usar el selector del sistema",[this]{take(false,false,false,ChooseWindow);});
  choice(2,"Escritorio","Capturar todas las pantallas",[this]{take(false,false,true);});
  modes->addStretch();landing->addLayout(modes);
  landing->addSpacing(14);
  auto links=new QHBoxLayout;
  links->setSpacing(10);
  links->addStretch();
  auto quickLink=[&](QAction *action,QString label,QString tip){
    auto b=new QPushButton(label);
    b->setObjectName("homeAction");
    b->setStyleSheet("QPushButton#homeAction { min-height:26px; }");
    b->setSizePolicy(QSizePolicy::Minimum,QSizePolicy::Fixed);
    b->setToolTip(tip);
    b->setAccessibleDescription(tip);
    b->setCursor(Qt::PointingHandCursor);
    connect(b,&QPushButton::clicked,action,&QAction::trigger);
    links->addWidget(b);
  };
  quickLink(repeatArea,"Repetir región","Reutilizar la última selección · Ctrl+Mayús+E");
  quickLink(scrollArea,"Con desplazamiento…","Unir varias capturas de un documento largo");
  quickLink(captureSettings,"Opciones…","Ajustar el retardo, el cursor y el guardado de capturas");
  links->addStretch();
  landing->addLayout(links);
  landing->addSpacing(18);
  auto tip=homeHint;
  tip->setTextFormat(Qt::PlainText);
  const QString guide="Arrastra una imagen, PDF o SVG de DOCapture  ·  Abrir Ctrl+O  ·  Pegar Ctrl+V";
  tip->setText(guide);
  homeTimer.setSingleShot(true);
  connect(&homeTimer,&QTimer::timeout,tip,[tip,guide]{tip->setText(guide);});
  tip->setObjectName("hint");tip->setWordWrap(true);tip->setAlignment(Qt::AlignCenter);
  landing->addWidget(tip);landing->addStretch(6);
  auto indicator=new QPushButton;
  indicator->setObjectName("updateIndicator");
  indicator->setCursor(Qt::PointingHandCursor);
  indicator->setToolTip("Abrir Acerca de y actualizaciones");
  indicator->setMinimumHeight(36);
  Updates::renderIndicator(indicator,Updates::State::Idle);
  landing->addWidget(indicator,0,Qt::AlignRight);
  v->addWidget(home,1);
  v->addWidget(panels,1);
  panels->setup(view,testing);
  setupAppearance(view,top);
  file->addAction("Recuperar trabajo…",this,[this]{recover();});
  file->addAction("Recuperación automática…",this,[this]{recoveryOptions();});
  connect(&recoveryTimer,&QTimer::timeout,this,[this]{
    if(dirty && !canvas->inGesture())recovery.snapshot(canvas->doc());
  });
  connect(canvas,&Canvas::replaced,this,[this]{layerRevision.reset();discardSnapshots();restoredFrom.clear();svgPath.clear();svgModified={};});
  recovery.warning=[w=QPointer<Editor>(this)](QString s){if(w)w->info(s);};
  setRecovery(qBound(0,cfg.value("recoverySeconds",30).toInt(),300));
  view->addAction("Buscar comando…",QKeySequence("Ctrl+K"),this,[this]{paletteDialog();})->setObjectName("searchCommands");
  view->addAction("Tamaño real (100 %)",QKeySequence("Ctrl+1"),this,[scroll]{scroll->scale(-1);});
  auto groupTools=view->addAction("Agrupar herramientas");
  groupTools->setCheckable(true);groupTools->setChecked(cfg.value("groupTools",true).toBool());
  connect(groupTools,&QAction::toggled,this,[this](bool on){cfg.setValue("groupTools",on);applyAppearance();});
  file->addAction("Perfiles de trabajo…",this,[this,groupTools]{
    panels->remember();
    if(!Profiles::manage(this,cfg,defaultKeys))return;
    delay->setValue(cfg.value("delay").toInt());
    cursor->setChecked(cfg.value("cursor").toBool());
    region->setChecked(cfg.value("region").toBool());
    {QSignalBlocker guard(groupTools);groupTools->setChecked(cfg.value("groupTools").toBool());}
    applyAppearance();
    panels->widthFromProfile();
    info("Perfil aplicado. El grosor inicial se usará en el próximo inicio.");
  });

  view->addAction("Fijar imagen",QKeySequence("Ctrl+Shift+F"),this,[this]{
    if(!readyForOutput())return;
    auto im=canvas->renderImage();
    if(!im.isNull()) (new PinWindow(im))->show();
  });

  view->addAction("Foco en el lienzo",QKeySequence("F7"),this,[this]{canvas->setFocus(Qt::ShortcutFocusReason);});
  view->addAction("Foco en las propiedades",QKeySequence("F8"),this,[this]{
    panels->setInspector(true);
    tabs->setCurrentIndex(0);tabs->tabBar()->setFocus(Qt::ShortcutFocusReason);
  });
  view->addAction("Foco en las herramientas",QKeySequence("F9"),this,[this]{
    if(!canvas->doc().image.isNull())panels->focusTools();
  });
  tabs->setAccessibleName("Inspector de propiedades");
  tabs->tabBar()->setAccessibleName("Secciones del inspector");
  auto zoom=new QWidget;
  auto zoomBar=new QHBoxLayout(zoom);
  zoomBar->setContentsMargins(0,0,0,0);
  zoomBar->setSpacing(0);
  auto inspectorToggle=new QPushButton("Inspector");
  inspectorToggle->setObjectName("inspectorToggle");
  panels->bindInspector(inspectorToggle);
  zoomBar->addWidget(inspectorToggle);
  auto percent=flat(button(zoomBar,"100 %",[scroll]{scroll->scale(-1);}));
  percent->setAccessibleName("Tamaño real");
  percent->setToolTip("Tamaño real · Ctrl+1");
  percent->setMinimumWidth(fontMetrics().horizontalAdvance("6400 %")+24);
  scroll->onZoom=[percent](double scale){
    percent->setVisible(scale>0);
    if(scale>0)percent->setText(QString::number(scale*100,'f',scale<.1?1:0)+" %");
  };
  percent->hide();
  flat(button(zoomBar,"−",[scroll]{scroll->scale(.8);},"Ctrl+-"));
  flat(button(zoomBar,"Ajustar",[scroll]{scroll->scale(0);},"Ctrl+0"));
  flat(button(zoomBar,"+",[scroll]{scroll->scale(1.25);},"Ctrl++"));
  statusBar()->addPermanentWidget(zoom);
#ifdef __GLIBC__
  // A second 4K repaint can leave a freed composite in the allocator.
  // Coalesce edits and return spare pages only after the user pauses.
  auto reclaim=new QTimer(this);
  reclaim->setSingleShot(true);
  connect(canvas,&Canvas::changed,reclaim,[this,reclaim]{
    if(canvas->doc().image.sizeInBytes()>=16*1024*1024)reclaim->start(100);
    else reclaim->stop();
  });
  connect(reclaim,&QTimer::timeout,this,[this]{
    if(!canvas->inGesture())returnUnusedMemory();
  });
#endif
  connect(canvas, &Canvas::changed, this, [this] {
    dirty = canvas->doc().revision!=savedRevision;
    if(!dirty)discardSnapshots();
    sync();
  });
  connect(canvas, &Canvas::picked, this, [this] { sync(); });
  connect(new QShortcut(Qt::Key_Escape, this), &QShortcut::activated, this,
          [this] { canvas->use(Move); });
  nextFrame.setSingleShot(true);
  connect(&nextFrame,&QTimer::timeout,this,[this]{sampleFrame();});
  connect(&cap, &Capture::ready, this, [this](QImage img, QString msg) {
    if(series){
      sampling=false;
      if(stopSeries){reviewSeries("Captura detenida.",true);return;}
      if(img.isNull()){reviewSeries(msg.isEmpty()?"La fuente dejó de responder.":msg,false);return;}
      img.setDevicePixelRatio(1);
      if(!repeatable(captureSource(),lastSource,img.size(),lastSize,lastRect)){
        reviewSeries("Ha cambiado la fuente o su resolución.",false);return;
      }
      appendFrame(img.copy(lastRect));
      return;
    }
    if (img.isNull()) {
      if(cap.cancelled){cancelSelection();return;}
      pending = 0;
      busy = false;
      reveal();
      info(msg);
      return;
    }
    img.setDevicePixelRatio(1);
    // A non-interactive portal fallback returns the workspace. Repeat it
    // through the same portal instead of switching back to the active screen.
    if(afterCrop && !pending && activeMode==Capture::Automatic && cap.portalImage && !cap.unknownSource)
      activeMode=Capture::Standard;
    const auto source=captureSource();
    const bool same=repeatable(source,lastSource,img.size(),lastSize,lastRect);
    if (pending) {
      int action = std::exchange(pending, 0);
      if (!same) {
        busy = false;
        reveal();
        info("Cambió la pantalla o su resolución. Vuelve a seleccionar la región.");
        return;
      }
      deliver(action, img.copy(lastRect), msg);
      return;
    }
    if (!afterCrop) {
      deliver(Region::Edit, img, msg);
      return;
    }
    if(request==Scrolling && source.isEmpty()){
      busy=false;reveal();info("Selecciona un monitor fijo o una sesión rápida para capturar con desplazamiento.");return;
    }
    Region picker(img, same ? lastRect : QRect(),
                  quickRegion,request==Scrolling);
    if(request==Element) picker.detectElements();
    picker.setMarker(cfg.value("loupeMarker",0).toInt());
    if(!cap.capturedOutput.isEmpty()){
      for(auto monitor:qApp->screens()) if(monitor->name()==cap.capturedOutput){
        picker.setScreen(monitor);
        picker.move(monitor->geometry().topLeft());
        break;
      }
    } else if (target && !cap.directImage) {
      picker.setScreen(target);
      picker.move(target->geometry().topLeft());
    }
    int action = picker.pick(activeMode==Capture::Desktop || activeMode==Capture::Standard);
    cfg.setValue("loupeMarker",picker.markerStyle());
    if (quickRegion && action == Region::Edit)
      action = Region::QuickText;
    if (action == QDialog::Rejected) {
      cancelSelection();
      return;
    }
    lastRect = picker.selection();
    lastSize = img.size();
    lastSource=source;
    lastTarget=target;
    lastMode=activeMode;
    lastOutput=cap.capturedOutput;
    lastCursor=request!=Scrolling && cursor->isChecked();
    if(request==Scrolling){
      auto first=picker.resultImage();
      QTimer::singleShot(0,this,[this,first]{
        series.emplace();
        samples=0;stopSeries=false;
        appendFrame(first);
      });
      return;
    }
    if (request==Normal && !Capture::portal() && refresh->isChecked()) {
      pending = action;
      QTimer::singleShot(250, this,
                         [this] { cap.grab(target, cursor->isChecked(),activeMode); });
      return;
    }
    deliver(action, picker.resultImage(), msg);
  });
  file->addSeparator();
  file->addAction("Acerca de y actualizaciones…")->setObjectName("aboutUpdates");
  file->addAction("Salir",QKeySequence("Ctrl+Q"),this,[this]{exitApplication();});
  for(auto menu:mainMenu->findChildren<QMenu*>())
    for(auto a:menu->actions())if(!a->shortcut().isEmpty())addAction(a);
  if(!actions().contains(selectArea))addAction(selectArea);
  sync();
  if (testing)
    return;
  if (!Capture::portal()) {
    if(!keysOwner)keysOwner=&cap;
    auto activate = [this, keys,keysOwner](bool on) {
      if (!keysOwner->hotkey(on, keys->currentIndex())) {
        shortcut->setChecked(false);
        info("Atajo ocupado. Puedes invocar --region desde el sistema.");
      }
    };
    connect(shortcut, &QCheckBox::toggled, this, activate);
    connect(keys, &QComboBox::currentIndexChanged, this,
            [this, activate,keysOwner](int index) {
              keysOwner->hotkey(false);
              Portable::put(cfg,"keyIndex", index);
              activate(shortcut->isChecked());
            });
    activate(shortcut->isChecked());
  }
  view->addAction("Ocultar en la bandeja",this,[this]{background();});
}

bool Editor::checkInterface() {
  QFile report("interface-results.txt");
  report.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text);
  QTextStream log(&report);
  log<<"Font "<<font().family()<<" / "<<fontMetrics().height()<<Qt::endl;
  for(const auto path:{":/ui/up.xpm",":/ui/down.xpm",":/ui/check.xpm"})
    if(QPixmap(path).isNull()){log<<"Missing "<<path<<Qt::endl;return false;}
  show();qApp->processEvents();
  if(!home->isVisible() || panels->isVisible())return false;
  resize(800,600);qApp->processEvents();
  if(qEnvironmentVariableIsSet("DOCAPTURE_UI_PREVIEW"))grab().save("inicio.png");
  for(auto b:centralWidget()->findChildren<QPushButton*>(Qt::FindDirectChildrenOnly))
    if(b->isVisible() && b->property("caption").isValid() && b->text().isEmpty())return false;
  auto regionAction=findChild<QAction*>("selectRegion");
  log<<"Region action "<<bool(regionAction)<<" registered "<<actions().contains(regionAction)<<Qt::endl;
  if(!regionAction || !actions().contains(regionAction) ||
     regionAction->shortcut()!=QKeySequence("Ctrl+Shift+N"))return false;
  auto badge=home->findChild<QPushButton*>("updateIndicator");
  if(!badge || !badge->isVisible() || badge->geometry().right()<home->width()-32 ||
     badge->geometry().bottom()<home->height()-32 || badge->geometry().intersects(homeHint->geometry()))return false;
  int cards=0,links=0;
  for(auto button:home->findChildren<QAbstractButton*>()){
    bool secondary=button->objectName()=="homeAction";
    log<<button->text()<<" "<<button->width()<<" x "<<button->height()<<" need "<<button->sizeHint().width()<<Qt::endl;
    if(button==badge)secondary=true;else if(secondary)++links;else ++cards;
    if(button->height()<(secondary?36:130) || button->width()<button->sizeHint().width()
       || !home->rect().contains(button->geometry()))return false;
  }
  if(cards!=3 || links!=3)return false;
  bool shortcutsOk=false;
  QTimer::singleShot(0,this,[&]{
    auto d=qobject_cast<QDialog*>(qApp->activeModalWidget());
    if(!d)return;
    auto close=qScopeGuard([&]{d->reject();});
    auto search=d->findChild<QLineEdit*>("filterTools");
    auto fields=d->findChildren<QComboBox*>("toolLetter");
    auto pages=d->findChild<QTabWidget*>("preferencesPages");
    auto warning=d->findChild<QLabel*>("keyConflict");
    if(!search || !pages || !warning || fields.size()<2)return;
    pages->setCurrentIndex(3);
    search->setText("zzzzzzzz");
    for(auto field:fields)if(!field->isHidden())return;
    search->clear();
    fields[0]->setCurrentIndex(1);fields[1]->setCurrentIndex(1);
    if(warning->isHidden())return;
    for(auto field:fields)field->setCurrentIndex(0);
    if(!warning->isHidden())return;
    if(qEnvironmentVariableIsSet("DOCAPTURE_UI_PREVIEW")){
      pages->setCurrentIndex(0);d->grab().save("preferencias.png");
    }
    shortcutsOk=true;
  });
  settingsDialog();
  if(!shortcutsOk)return false;
  log<<"Preferences search and conflicts OK"<<Qt::endl;
  auto inspector=findChild<QScrollArea*>("inspector");
  if(!inspector) return false;
  for(auto button:findChildren<QPushButton*>("section")) button->setChecked(true);
  QImage base(400,250,QImage::Format_RGB32);
  base.fill(Qt::white);
  canvas->load({base,{{Arrow,{35,40},{230,180},QColor("#2563eb"),6}}});
  canvas->select(0);
  show();
  for(auto size:{QSize(800,600),QSize(1024,680),QSize(1843,1050)}) {
    resize(size);
    qApp->processEvents();
    qApp->processEvents();
    if(qEnvironmentVariableIsSet("DOCAPTURE_UI_PREVIEW"))
      grab().save(size.width()==1024?"editor.png":QString("editor-%1.png").arg(size.width()));
    if(badge->isVisible())return false;
    log<<"Window "<<width()<<" x "<<height()<<" overflow "
       <<inspector->horizontalScrollBar()->maximum()<<" / "<<toolArea->horizontalScrollBar()->maximum()
       <<" panels "<<inspector->width()<<" / "<<toolArea->width()
       <<" canvas "<<viewPort->width()<<" inspector "<<inspector->isVisible()<<Qt::endl;
    for(auto b:findChildren<QPushButton*>()) {
      if(b->isVisible() && b->parentWidget()==centralWidget() && !centralWidget()->rect().contains(b->geometry())) {log<<"Outside bar "<<b->text()<<Qt::endl;return false;}
      if(b->isVisible() && b->width()<b->sizeHint().width()){
        log<<"Clipped ["<<b->text()<<"] "<<b->width()<<" need "<<b->sizeHint().width()<<Qt::endl;
        return false;
      }
    }
    if((inspector->isVisible() && inspector->horizontalScrollBar()->maximum()) || toolArea->horizontalScrollBar()->maximum())
      return false;
  }
  auto initial=cfg.value("appearance/theme",0).toInt();
  for(auto mode:{1,0,initial}){
    changeTheme(mode);qApp->processEvents();
    if(mode<2 && qApp->property("lightTheme").toBool()!=(mode==1))return false;
  }
  for(auto &family:families){
    for(auto action:family.button->menu()->actions()){
      if(!action->isVisible())continue;
      action->trigger();
      if(canvas->tool!=family.current || family.button->text()!=names[canvas->tool])return false;
    }
  }
  for(int t=0;t<Picture;++t){
    canvas->use(t);qApp->processEvents();
    if(inspector->horizontalScrollBar()->maximum()){log<<"Overflow "<<t<<" "<<inspector->horizontalScrollBar()->maximum()<<" "<<inspector->width()<<" "<<inspector->widget()->minimumSizeHint().width()<<Qt::endl;return false;}
  }
  canvas->select(0);qApp->processEvents();
  auto click=[&](QSpinBox *field,bool up){
    QStyleOptionSpinBox opt;
    opt.initFrom(field);
    opt.frame=field->hasFrame();
    opt.buttonSymbols=field->buttonSymbols();
    opt.subControls=QStyle::SC_All;
    auto part=up?QStyle::SC_SpinBoxUp:QStyle::SC_SpinBoxDown;
    auto rect=field->style()->subControlRect(QStyle::CC_SpinBox,&opt,part,field);
    QPointF pt=rect.center();
    log<<field->accessibleName()<<" "<<field->width()<<"x"<<field->height()
       <<" arrow "<<rect.width()<<"x"<<rect.height()<<" at "<<pt.x()<<","<<pt.y()<<Qt::endl;
    QMouseEvent down(QEvent::MouseButtonPress,pt,field->mapToGlobal(pt),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
    QMouseEvent release(QEvent::MouseButtonRelease,pt,field->mapToGlobal(pt),Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
    qApp->sendEvent(field,&down);
    qApp->sendEvent(field,&release);
    log<<"Value "<<field->value()<<Qt::endl;
  };
  click(stroke,true);
  click(opacity,false);
  if(canvas->doc().marks.at(0).width!=7 || canvas->doc().marks.at(0).opacity!=99) return false;
  click(stroke,false);
  click(opacity,true);
  return canvas->doc().marks.at(0).width==6 && canvas->doc().marks.at(0).opacity==100;
}
