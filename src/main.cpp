#include "paper.h"
#include "teaching.h"
#include <optional>
#include "repeat.h"
#include "scrollshot.h"
#include "standby.h"
#include "panels.h"
#include "theme.h"
#include "recovery.h"
#include "profiles.h"
#include "formats.h"
#include "dialogs.h"
#include "actionbar.h"
#include "canvasview.h"
#include "commands.h"
#include "capture.h"
#include "pdfview.h"
#include "projectpath.h"
#include "region.h"
#include "studio.h"
#include "workspace.h"
#include "texttools.h"
#include <QtNetwork>
#include <functional>
#include <algorithm>
#include <utility>

static QIcon toolIcon(int tool) {
  QIcon icon;
  for (auto state : {QIcon::Off, QIcon::On}) {
    QPixmap pix(48, 48);
    pix.fill(Qt::transparent);
    QPainter p(&pix);
    p.scale(2, 2);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(QColor(state==QIcon::Off && !qApp->property("lightTheme").toBool()?"#bfdbfe":"#0b1c34"), 1.8,
                  Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    switch (tool) {
    case 20:
    case 21:
      if(tool==21){p.translate(24,0);p.scale(-1,1);}
      p.drawPolyline(QPolygon{{9,5},{3,11},{9,17}});
      {QPainterPath path;path.moveTo(3,11);path.lineTo(14,11);path.quadTo(21,11,21,19);p.drawPath(path);}
      break;
    case 22:
      p.drawLine(4,6,20,6);p.drawLine(9,3,15,3);
      p.drawPolyline(QPolygon{{6,6},{7,21},{17,21},{18,6}});
      p.drawLine(10,10,10,17);p.drawLine(14,10,14,17);break;
    case 23:
      p.drawRoundedRect(2,5,20,15,3,3);p.drawEllipse(8,9,8,8);p.drawLine(8,3,16,3);break;
    case Move:
      p.drawPolygon(QPolygon{{4, 3}, {20, 13}, {13, 14}, {10, 21}});
      break;
    case Crop:
      p.drawPolyline(QPolygon{{6, 2}, {6, 18}, {22, 18}});
      p.drawPolyline(QPolygon{{2, 6}, {18, 6}, {18, 22}});
      break;
    case Arrow:
      p.drawLine(4, 20, 20, 4);
      p.drawPolyline(QPolygon{{10, 4}, {20, 4}, {20, 14}});
      break;
    case Box:
      p.drawRect(3, 5, 18, 14);
      break;
    case Oval:
      p.drawEllipse(2, 5, 20, 14);
      break;
    case Step:
      p.drawEllipse(3, 3, 18, 18);
      p.drawPolyline(QPolygon{{10, 10}, {13, 8}, {13, 16}});
      break;
    case Text:
      p.drawPolyline(QPolygon{{4, 8}, {4, 4}, {20, 4}, {20, 8}});
      p.drawLine(12, 4, 12, 20);
      p.drawLine(8, 20, 16, 20);
      break;
    case Pen:
      p.drawPolygon(QPolygon{{3, 21}, {4, 16}, {17, 3}, {21, 7}, {8, 20}});
      p.drawLine(14, 6, 18, 10);
      break;
    case Highlight:
      p.drawLine(4, 19, 20, 19);
      p.drawPolygon(QPolygon{{6, 12}, {15, 3}, {20, 8}, {11, 17}});
      break;
    case Bubble:
      p.drawRoundedRect(2, 3, 20, 14, 4, 4);
      p.drawLine(10, 17, 5, 21);
      break;
    case Mosaic:
      for (int x = 3; x <= 16; x += 7)
        for (int y = 3; y <= 16; y += 7)
          p.fillRect(x, y, 5, 5, p.pen().color());
      break;
    case Blur:
      for (int y = 4; y <= 20; y += 4)
        p.drawLine(3 + abs(12 - y) / 2, y, 21 - abs(12 - y) / 2, y);
      break;
    case Focus:
      p.drawRoundedRect(2, 3, 20, 18, 3, 3);
      p.drawEllipse(7, 7, 10, 10);
      break;
    case TutorialMark:
      p.drawRoundedRect(5,2,14,20,7,7);
      p.drawLine(5,10,19,10);p.drawLine(12,2,12,10);
      p.drawLine(9,6,9,7);break;
    case StrokeMark:
      p.drawEllipse(2,16,5,5);p.drawEllipse(17,3,5,5);p.drawLine(6,17,18,7);break;
    case Lens:
      p.drawEllipse(3, 3, 13, 13);
      p.drawLine(15, 15, 21, 21);
      p.drawLine(7, 9, 12, 9);
      p.drawLine(9, 7, 9, 12);
      break;
    case Cover:
      p.fillRect(QRect(3, 6, 18, 12), p.pen().color());
      break;
    }
    p.end();
    icon.addPixmap(pix, QIcon::Normal, state);
  }
  return icon;
}
static QString folder() {
#ifdef Q_OS_WIN
  return QCoreApplication::applicationDirPath() + "/config";
#else
  return QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
#endif
}
class Editor : public QMainWindow {
  friend class Resident;
  QAction *closeImage=nullptr;
  QMenu *mainMenu=new QMenu(this);
  QWidget *home=new QWidget;
  QList<QPushButton*> documentButtons;
  Canvas *canvas = new Canvas;
  QLabel *homeHint=new QLabel;
  QTimer homeTimer;
  void fitHeader(){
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
  void resizeEvent(QResizeEvent *event) override {
    QMainWindow::resizeEvent(event);
    fitHeader();
    if(home->isVisible()){
      homeHint->setMaximumWidth(qMax(260,width()-60));
    }
  }
  void dragEnterEvent(QDragEnterEvent *e) override {
    const auto files=e->mimeData()->urls();
    if(files.size()==1 && files.first().isLocalFile() && QFileInfo(files.first().toLocalFile()).isFile())
      e->acceptProposedAction();
  }
  void dropEvent(QDropEvent *e) override {
    auto files=e->mimeData()->urls();
    if(files.size()!=1 || !files.first().isLocalFile())return;
    e->setDropAction(Qt::CopyAction);e->accept();
    open(files.first().toLocalFile());
  }
  CanvasView *viewPort=nullptr;
  std::function<void()> suspend;
  bool rapidActive=false;
  bool simulatedTray=false;
  Capture cap{this};
  QSettings cfg{folder() + "/capture.ini", QSettings::IniFormat};
  QComboBox *screens = new QComboBox;
  QComboBox *waylandMode = nullptr;
  QSpinBox *delay = new QSpinBox, *stroke = new QSpinBox;
  QCheckBox *cursor = new QCheckBox("Incluir cursor"),
            *region = new QCheckBox("Seleccionar región"),
            *shortcut = new QCheckBox("Atajo global");
  QListWidget *layers = new QListWidget;
  QList<QPushButton *> tools;
  QPushButton *undoBtn, *redoBtn, *color;
  QSystemTrayIcon *tray = nullptr;
  QPointer<QDialog> studio;
  quint64 savedRevision=0;
  bool dirty = false, busy = false;
  QStringList names = {"Mover",      "Recortar", "Flecha",    "Rectángulo",
                       "Elipse",     "Paso",     "Texto",     "Lápiz",
                       "Cubrir",     "Resaltar", "Bocadillo", "Pixelar",
                       "Desenfocar", "Foco",     "Lupa", "Tutorial", "Trazos", "Imagen"};
  QComboBox *styles = new QComboBox;
  QPushButton *keysButton=new QPushButton;
  QComboBox *firstEnd=new QComboBox,*lastEnd=new QComboBox;
  QLabel *propertyHint = new QLabel;
  QScrollArea *toolArea = new QScrollArea;
  QTabWidget *tabs=new QTabWidget;
  QLabel *title=new QLabel;
  QPushButton *fillButton=nullptr, *stepOptions=nullptr;
  QCheckBox *outline=new QCheckBox("Trazo"),*filled=new QCheckBox("Relleno");
  QSpinBox *rotation=new QSpinBox, *fontSize=new QSpinBox;
  static QIcon sample(QColor c){
    QPixmap pix(36,36);
    pix.fill(Qt::transparent);
    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing);
    p.setBrush(c);
    p.setPen(QPen(QColor("#8692a3"),2));
    p.drawRoundedRect(2,2,32,32,6,6);
    p.end();
    return QIcon(pix);
  }
  QComboBox *aspect=new QComboBox;
  QColor currentFill() const {
    return canvas->selected<0?canvas->fills[canvas->tool]:canvas->doc().marks.at(canvas->selected).fill;
  }
  QPushButton *favorite=new QPushButton("Estilos");
  QPushButton *organizeSet=new QPushButton("Alinear y distribuir");
  QList<QShortcut*> toolKeys;
  const QString defaultKeys="VCFRENTPOHBDXALJU";
  QString keyFor(int i) const {
    return cfg.value(QString("keys/%1").arg(i),defaultKeys.mid(i,1)).toString();
  }
  QPushButton *shadeButton=new QPushButton("Sombra…");
  QPushButton *textButton=new QPushButton("Editar texto…");
  int activeType() const {
    int i=canvas->selected;
    return i<0?canvas->tool:canvas->doc().marks.at(i).type;
  }
  Mark currentStyle() const {
    int t=activeType();
    if(canvas->selected>=0)return canvas->doc().marks.at(canvas->selected);
    Mark m{t,{},{},canvas->ink,canvas->widthPx};
    m.fill=currentFill();m.outline=!canvas->noStroke[t];
    m.variant=canvas->defaults[t];m.fontPixels=canvas->bubblePixels;
    m.shadow=canvas->shadows[t];m.rich=canvas->textStyle[t];
    return m;
  }
  void stylesMenu(QMenu *menu){
    menu->clear();
    int t=activeType();
    auto key=QString("library/%1").arg(t==Picture?15:t==TutorialMark?16:t==StrokeMark?17:t);
    auto entries=QJsonDocument::fromJson(cfg.value(key).toByteArray()).object();
    if(cfg.contains(QString("favorite/%1/color").arg(t==Picture?15:t==TutorialMark?16:t==StrokeMark?17:t)))
      menu->addAction("Favorito anterior",this,[this]{oldFavorite();});
    for(auto name:entries.keys()){
      Mark m{};m.type=t;m.readStyle(entries[name].toObject());
      auto label=QString(name).replace("&","&&");
      menu->addAction(sample(m.color),label,this,[this,m]{canvas->applyPreset(m);});
    }
    if(!menu->isEmpty())menu->addSeparator();
    menu->addAction("Guardar estilo como…",this,[this,key,entries]() mutable {
      auto name=QInputDialog::getText(this,"Biblioteca de estilos","Nombre del estilo").trimmed();
      if(name.isEmpty())return;
      if(name.size()>64){info("El nombre admite hasta 64 caracteres.");return;}
      if(entries.contains(name) && QMessageBox::question(this,"Estilos","¿Sustituir el estilo «"+name+"»?",
         QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
      auto m=currentStyle();
      if(!m.rich.isEmpty()){
        auto run=m.rich.at(0).toArray();
        if(run.size()==8){run[0]=0;run[1]=0;m.rich=QJsonArray{QJsonValue(run)};}
      }
      entries[name]=m.styleData();
      cfg.setValue(key,QJsonDocument(entries).toJson(QJsonDocument::Compact));
      info("Estilo guardado · "+name);
    });
    if(!entries.isEmpty())menu->addAction("Eliminar estilo…",this,[this,key,entries]() mutable {
      auto name=QInputDialog::getItem(this,"Biblioteca de estilos","Eliminar estilo",entries.keys(),0,false);
      if(name.isEmpty() || QMessageBox::question(this,"Estilos","¿Eliminar «"+name+"»?",
         QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
      entries.remove(name);cfg.setValue(key,QJsonDocument(entries).toJson(QJsonDocument::Compact));
    });
  }
  void shadowDialog(){
    auto m=currentStyle();auto value=m.shadow;
    QDialog d(this);
    auto root=Dialogs::root(d,"Sombra · "+names[m.type],480,505);
    auto preview=new Dialogs::Preview;
    root->addWidget(preview,1);
    auto on=new QCheckBox("Mostrar sombra");
    on->setChecked(true);root->addWidget(on);
    auto form=Dialogs::form(root);
    auto field=[&](QString label,int low,int high,int n,QString unit){
      auto spin=new QSpinBox;spin->setRange(low,high);spin->setValue(n);spin->setSuffix(unit);
      form->addRow(label,Dialogs::slider(*spin,label));return spin;
    };
    auto x=field("Horizontal",-100,100,value.offset.x()," px");
    auto y=field("Vertical",-100,100,value.offset.y()," px");
    auto blur=field("Desenfoque",0,32,value.blur," px");
    auto alpha=field("Opacidad",0,100,qRound(value.color.alphaF()*100)," %");
    auto color=new QPushButton("Color de sombra…");color->setAutoDefault(false);root->addWidget(color);
    auto refresh=[&]{
      value.enabled=on->isChecked();value.offset={x->value(),y->value()};value.blur=blur->value();
      value.color.setAlphaF(alpha->value()/100.);
      color->setIcon(sample(value.color));
      QImage out(510,230,QImage::Format_RGB32);out.fill(QColor("#e4edf7"));
      QPainter p(&out);p.setRenderHint(QPainter::Antialiasing);
      auto card=[](QPainter &q){q.setPen(Qt::NoPen);q.setBrush(Qt::white);q.drawRoundedRect(QRectF(132,67,246,96),13,13);};
      value.paint(p,QRectF(132,67,246,96),out.size(),card);card(p);
      p.setPen(QColor("#12233c"));auto f=p.font();f.setPixelSize(26);f.setBold(true);p.setFont(f);
      p.drawText(out.rect(),Qt::AlignCenter,"DOCapture");p.end();
      preview->display(out);
    };
    connect(color,&QPushButton::clicked,&d,[&]{
      auto c=QColorDialog::getColor(value.color,&d,"Color de sombra");
      if(c.isValid()){value.color=c;refresh();}
    });
    for(auto field:{x,y,blur,alpha})connect(field,&QSpinBox::valueChanged,&d,refresh);
    connect(on,&QCheckBox::toggled,&d,refresh);
    refresh();Dialogs::footer(d,root,"Aplicar");
    if(d.exec())canvas->changeShadow(value);
  }
  bool readyForOutput(){
    if(canvas->inGesture()){
      info("Termina el arrastre o pulsa Esc antes de continuar.");
      return false;
    }
    if(canvas->doc().image.isNull()){
      info("Captura, abre o pega una imagen antes de continuar.");
      return false;
    }
    return true;
  }
  void copyImage(){
    if(!readyForOutput())return;
    const auto image=canvas->renderImage();
    if(image.isNull()){info("No se pudo preparar la imagen. Se conserva el portapapeles.");return;}
    qApp->clipboard()->setImage(image);
    info("Imagen copiada");
  }
  void contextAt(QPoint global){
    QMenu menu;
    int i=canvas->selected;
    if(canvas->movable(i)){
      auto m=canvas->doc().marks.at(i);
      if(!canvas->multiple()){
        if(m.type==Text || m.type==Bubble)menu.addAction("Editar texto…",canvas,&Canvas::editText);
        if(m.hasPoint() && (m.customPoint || (m.cubic() && !m.points.isEmpty())))menu.addAction("Restablecer punto de control",canvas,&Canvas::resetPoint);
        if(Mark::canShadow(m.type))menu.addAction("Sombra…",this,[this]{shadowDialog();});
        if(!favorite->isHidden())stylesMenu(menu.addMenu("Estilos"));
        menu.addSeparator();
        menu.addAction("Subir capa",this,[this]{canvas->reorder(1);});
        menu.addAction("Bajar capa",this,[this]{canvas->reorder(-1);});
      }else menu.addAction("Organizar selección…",this,[this]{arrangeDialog();});
      menu.addAction("Duplicar",canvas,&Canvas::duplicate);
      menu.addAction("Eliminar",canvas,&Canvas::erase);
      menu.addSeparator();
    }
    menu.addAction("Deshacer",this,[this]{canvas->undo();})->setEnabled(canvas->canUndo());
    menu.addAction("Rehacer",this,[this]{canvas->undo(true);})->setEnabled(canvas->canRedo());
    menu.addAction("Copiar imagen",this,&Editor::copyImage);
    menu.addAction("Exportar…",this,[this]{save(false);});
    menu.exec(global);
  }
  void oldFavorite(){
    int t=activeType();
    auto k=QString("favorite/%1/").arg(t==Picture?15:t==TutorialMark?16:t==StrokeMark?17:t);
    Mark m{};m.type=t;
    m.color=cfg.value(k+"color").value<QColor>();
    m.width=cfg.value(k+"width").toInt();
    m.variant=qBound(0,cfg.value(k+"variant").toInt(),qMax(0,styles->count()-1));
    m.fill=cfg.value(k+"fill").value<QColor>();
    m.outline=cfg.value(k+"outline",true).toBool();
    m.fontPixels=cfg.value(k+"pixels").toInt();
    canvas->applyPreset(m);
  }
  void refreshStyle() {
    QSignalBlocker block(styles);
    styles->clear();
    int i = canvas->selected;
    int t = i >= 0 ? canvas->doc().marks.at(i).type : canvas->tool;
    QString help;
    switch (t) {
    case TutorialMark:
      styles->addItems(Teaching::symbols);
      help="Haz clic para colocar el símbolo o arrastra para ajustar su tamaño.";break;
    case StrokeMark:
      styles->addItems(Teaching::strokes);
      help="Arrastra entre dos puntos. Para llaves y tachados, delimita el área del texto.";break;
    case Move: help="Ctrl + clic añade o quita objetos. Alt al arrastrar desactiva las guías.";break;
    case Crop: help="Arrastra para recortar. Deshaz con Ctrl+Z."; break;
    case Pen: help="Dibuja a mano alzada. Usa Mover para ajustar el tamaño.";break;
    case Oval: help="Arrastra para dibujar una elipse.";break;
    case Arrow:
      styles->addItems(
          {"Flecha simple", "Doble punta", "Discontinua", "Línea sin punta", "Flecha curva", "Conector en codo","Punta sólida","Curva de dos controles"});
      break;
    case Step:
      styles->addItems({"Círculo", "Cuadrado", "Rombo"});
      break;
    case Box:
    case Picture:
      styles->addItems(
          {"Recto", "Redondeado", "Sombra", "Redondeado y sombra"});
      break;
    case Lens:
      styles->addItems(
          {"Aumento 2×", "Aumento 3×", "Aumento 4×", "Aumento 5×"});
      help = "Arrastra del origen al centro de la lupa.";
      break;
    case Focus:
      styles->addItems({"Rectángulo","Elipse"});
      help = "Delimita una o varias zonas.";
      break;
    case Highlight:
      help = "Arrastra sobre el texto.";
      break;
    case Mosaic:
    case Blur:
      styles->addItems({"Rectángulo","Elipse"});
      help = "El grosor regula la intensidad. Para ocultar datos usa Cubrir.";
      break;
    case Bubble:
      styles->addItems({"Abajo izquierda","Abajo derecha","Sin cola","Arriba izquierda","Arriba derecha"});
      help="Doble clic para editar. Arrastra una esquina para ajustar el tamaño.";break;
    case Text:
      styles->addItems({"Negrita","Normal","Cursiva"});
      help = "Doble clic para editar. Arrastra una esquina para ajustar el tamaño.";
      break;
    case Cover:
      help = "Cubre los datos y comparte la imagen exportada. El proyecto conserva el original.";
      break;
    }
    auto mark=i>=0?&canvas->doc().marks.at(i):nullptr;
    title->setText(names[t]);
    bool shape=Mark::shape(t), edit=!mark || canvas->movable(i);
    auto fill=currentFill();
    outline->setVisible(shape);
    filled->setVisible(shape);
    filled->setChecked(fill.isValid());
    filled->setEnabled(edit);
    outline->setChecked(mark?mark->outline:!canvas->noStroke[t]);
    outline->setEnabled(edit && fill.isValid() && fill.alpha());
    fillButton->setVisible(shape && fill.isValid());
    fillButton->setEnabled(edit);
    if(fill.isValid()) fillButton->setIcon(sample(fill));
    fillButton->setText(QString("%1 %").arg(qRound(fill.alphaF()*100)));
    bool line=!shape || outline->isChecked();
    color->setVisible(line && t>=Arrow && t!=Cover && t!=Mosaic && t!=Blur && t!=Focus && t!=Picture);
    color->setText(shape?"Trazo":"Color");
    QSignalBlocker textHold(fontSize);
    fontSize->setVisible(t==Bubble);
    fontSize->setEnabled(edit);
    if(t==Bubble) fontSize->setValue(mark?(mark->fontPixels?mark->fontPixels:mark->width*5):canvas->bubblePixels);
    stroke->setVisible(t>=Arrow && t!=Cover && t!=Focus && t!=Highlight && line);
    stroke->setPrefix((t==Blur || t==Mosaic)?"Intensidad  ":t==Lens || t==Step || t==Text?"Tamaño  ":"Grosor  ");
    aspect->setVisible(t==Crop);
    stepOptions->setVisible(t==Step);
    rotation->setVisible(mark && Mark::rotates(t));
    rotation->setEnabled(edit);
    QSignalBlocker hold(rotation);
    rotation->setValue(mark?mark->angle:0);
    styles->setVisible(styles->count() > 0);
    int variant=mark?mark->variant:canvas->defaults[t];
    if(styles->count())styles->setCurrentIndex(t==StrokeMark?variant%16:variant);
    bool lineEnds=t==StrokeMark && variant%16<3 && !canvas->multiple();
    firstEnd->setVisible(lineEnds);lastEnd->setVisible(lineEnds);
    firstEnd->setEnabled(edit);lastEnd->setEnabled(edit);
    firstEnd->setCurrentIndex(variant/16%5);lastEnd->setCurrentIndex(variant/80);
    keysButton->setVisible(t==TutorialMark && variant==9 && !canvas->multiple());
    keysButton->setEnabled(edit);
    keysButton->setText("Editar teclas…");
    if(t==TutorialMark){
      if(variant!=9)stroke->hide();
      else help="Combinación   "+propertyHint->fontMetrics().elidedText(mark?mark->text:canvas->keyLabel,Qt::ElideRight,190);
    }
    bool many=canvas->multiple();
    if(mark && Mark::rotates(t) && edit && help.isEmpty()) help="Arrastra el tirador circular para girar. Mayús ajusta el giro a 15°.";
    if(mark && mark->hasPoint())help=t==Arrow?"Arrastra los controles amarillos para curvar la flecha.":"Arrastra el punto amarillo para mover la punta. Doble clic para editar.";
    if(!mark && t==Arrow)help="Arrastra desde el origen hasta donde quieras señalar.";
    if(!mark && t==Box)help="Arrastra entre dos esquinas para dibujar un rectángulo.";
    if(!mark && t==Step)help="Haz clic en cada punto para numerar los pasos.";
    if(t==Move)help="Arrastra desde una zona vacía para seleccionar varios objetos. Ctrl + clic cambia la selección.";
    if(mark && !mark->rich.isEmpty()){
      fontSize->hide();
      if(t==Text){stroke->hide();styles->hide();}
    }
    textButton->setVisible(!many && mark && (t==Bubble || t==Text));
    textButton->setEnabled(edit);
    shadeButton->setVisible(!many && Mark::canShadow(t));
    shadeButton->setEnabled(edit);
    shadeButton->setText((mark?mark->shadow.enabled:canvas->shadows[t].enabled)?"Editar sombra…":"Sombra…");
    favorite->setVisible(!many && t>=Arrow && t!=Cover && t!=Focus);
    favorite->setEnabled(edit);
    organizeSet->setVisible(many);
    if(many){
      title->setText(QString("%1 objetos").arg(canvas->selection().size()));
      for(QWidget *w:QList<QWidget*>{outline,filled,fillButton,color,fontSize,stroke,stepOptions,rotation,styles}) w->hide();
      help="Arrastra una esquina para escalar o el tirador circular para girar. Mayús ajusta el giro a 15°. Ctrl + clic cambia la selección. Esc la cancela.";
    }
    propertyHint->setText(help);
    propertyHint->setVisible(!help.isEmpty());
  }
  QPushButton *removeButton=nullptr;
  std::shared_ptr<Recovery> recoveryOwner;
  Recovery &recovery;
  QTimer recoveryTimer;
  QString restoredFrom;
  EditorPanels *panels=nullptr;
  void discardSnapshots(){
    if(!testingUI && !recovery.clear())info("No se pudieron eliminar todas las copias de recuperación.");
  }
  void setRecovery(int seconds){
    recoveryTimer.stop();
    if(seconds>0 && !testingUI)recoveryTimer.start(seconds*1000);
    else discardSnapshots();
  }
  void recoveryOptions(){
    QDialog d(this);
    auto layout=Dialogs::root(d,"Recuperación automática",520,340);
    layout->addWidget(Dialogs::label("Conserva las tres últimas revisiones con cambios. Las copias incluyen las imágenes originales, incluso las zonas cubiertas. Al guardar, cambiar de documento o cerrar normalmente se eliminan las copias de la sesión."));
    QComboBox period;
    period.setAccessibleName("Intervalo de recuperación");
    for(int n:{0,15,30,60,120,300})period.addItem(n?QString("Cada %1 segundos").arg(n):QString("Desactivada"),n);
    period.setCurrentIndex(qMax(0,period.findData(cfg.value("recoverySeconds",30).toInt())));
    layout->addWidget(&period);
    auto location=Dialogs::label(QDir::toNativeSeparators(folder()+"/recovery"));
    location->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(location);layout->addStretch();
    Dialogs::footer(d,layout,"Aplicar");
    if(!d.exec())return;
    auto seconds=period.currentData().toInt();
    cfg.setValue("recoverySeconds",seconds);setRecovery(seconds);
  }
  void changeTheme(int mode){
    Theme::apply(mode);
    for(int i=0;i<tools.size();++i)tools[i]->setIcon(toolIcon(i));
    for(auto &family:families)
      for(int i=0;i<family.ids.size();++i)
        family.button->menu()->actions()[i]->setIcon(toolIcon(family.ids[i]));
    for(auto b:findChildren<QPushButton*>("space"))
      b->setIcon(Workspace::icon(b->property("workspaceIcon").toInt(),b->isChecked()));
    undoBtn->setIcon(toolIcon(20));redoBtn->setIcon(toolIcon(21));
    for(auto b:findChildren<QPushButton*>())if(b->property("glyph").isValid())
      b->setIcon(Header::icon(b->property("glyph").toInt()));
    applyAppearance();
  }
  void setupAppearance(QMenu *view,ActionBar *top){
    auto theme=view->addMenu("Tema");
    auto choices=new QActionGroup(theme);
    int current=cfg.value("appearance/theme",0).toInt();
    QStringList modes={"Oscuro","Claro","Automático"};
    for(int i=0;i<modes.size();++i){
      auto a=theme->addAction(modes[i]);
      a->setCheckable(true);a->setChecked(i==current);choices->addAction(a);
      connect(a,&QAction::triggered,this,[this,i]{cfg.setValue("appearance/theme",i);changeTheme(i);});
    }
    connect(qApp->styleHints(),&QStyleHints::colorSchemeChanged,this,[this]{
      if(cfg.value("appearance/theme",0).toInt()==2)changeTheme(2);
    });
    auto railMenu=view->addMenu("Barra de herramientas");
    for(int i=1;i<tools.size();++i){
      auto toggle=railMenu->addAction(names.at(i));
      toggle->setCheckable(true);
      auto key="toolbar/tool"+QString::number(i);
      toggle->setChecked(cfg.value(key,true).toBool());
      connect(toggle,&QAction::toggled,this,[this,key](bool on){cfg.setValue(key,on);applyAppearance();});
    }
    auto customization=view->addMenu("Barra superior");
    for(int i=0;i<top->count();++i){
      auto b=qobject_cast<QPushButton*>(top->itemAt(i)->widget());
      if(!b || b->property("permanent").toBool() || b->accessibleName()=="Capturar" || b->objectName()=="captureOptions")continue;
      auto key="bar/"+b->accessibleName();
      auto toggle=customization->addAction(b->accessibleName());
      toggle->setCheckable(true);
      toggle->setChecked(cfg.value(key,true).toBool());
      b->setProperty("configured",toggle->isChecked());b->setVisible(toggle->isChecked());
      connect(toggle,&QAction::toggled,this,[this,key,b](bool show){
        b->setProperty("configured",show);b->setVisible(show && (!documentButtons.contains(b) || !canvas->doc().image.isNull()));cfg.setValue(key,show);
      });
    }
    for(auto menu:{railMenu,customization}){
      menu->addSeparator();
      menu->addAction("Mostrar todo",this,[menu]{
        for(auto a:menu->actions())if(a->isCheckable())a->setChecked(true);
      });
    }
  }
public:
  bool recover(bool startup=false){
    auto files=recovery.available();
    if(files.isEmpty()){
      if(!startup)info("No hay copias pendientes de sesiones anteriores.");
      return false;
    }
    QDialog d(this);
    auto root=Dialogs::root(d,"Recuperar trabajo",560,390);
    root->addWidget(Dialogs::label("Se encontraron copias locales de sesiones anteriores. Selecciona una revisión para abrirla como documento sin guardar."));
    QListWidget list;list.setAccessibleName("Revisiones recuperables");
    for(const auto &path:files){
      QFileInfo f(path);
      auto item=new QListWidgetItem(f.lastModified().toString("dd/MM/yyyy   HH:mm:ss")+"    ·    "+QLocale().formattedDataSize(f.size()),&list);
      item->setToolTip(path);
    }
    root->addWidget(&list);list.setCurrentRow(0);
    auto buttons=Dialogs::footer(d,root,"Recuperar");
    buttons->button(QDialogButtonBox::Cancel)->setText("Más tarde");
    auto remove=buttons->addButton("Eliminar selección",QDialogButtonBox::DestructiveRole);
    connect(remove,&QPushButton::clicked,&d,[&]{
      int i=list.currentRow();
      if(i<0 || QMessageBox::question(&d,"Eliminar","¿Eliminar esta revisión del disco?",QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
      if(!QFile::remove(files.at(i))){QMessageBox::warning(&d,"Recuperación","No se pudo eliminar la copia.");return;}
      files.removeAt(i);delete list.takeItem(i);
      if(files.isEmpty())d.reject();
    });
    if(!d.exec() || list.currentRow()<0 || !confirm())return false;
    auto path=files.at(list.currentRow());
    QFile file(path);
    if(!file.open(QIODevice::ReadOnly)||file.size()>Canvas::maxProjectBytes||!canvas->restore(file.readAll())){
      QMessageBox::warning(this,"Recuperación","No se pudo abrir esta copia. Prueba otra revisión.");return false;
    }
    restoredFrom=path;
    reveal();info("Copia recuperada. Guarda el proyecto con Ctrl+S.");
    return true;
  }
private:
  bool testingUI=false;
  struct Family {
    QString name;
    QList<int> ids;
    QToolButton *button=nullptr;
    int current=-1;
  };
  QList<Family> families={{"Formas",{Box,Oval}},{"Textos",{Text,Bubble}},
    {"Dibujo",{Pen,Highlight}},{"Tutoriales",{TutorialMark,StrokeMark}},{"Privacidad",{Cover,Mosaic,Blur}},{"Atención",{Focus,Lens}}};
  QList<QFrame*> rules;
  void choose(Family &f,int i){
    f.current=i;
    f.button->setText(names[i]);f.button->setIcon(toolIcon(i));
    f.button->setAccessibleName(f.name+" · "+names[i]);
    f.button->setToolTip(tools[i]->toolTip()+"  ·  "+f.name);
    if(!testingUI && cfg.value("family/"+f.name,-1).toInt()!=i)cfg.setValue("family/"+f.name,i);
  }
  void installFamilies(QVBoxLayout *bar){
    for(auto &f:families){
      auto b=f.button=new QToolButton;
      b->setObjectName("family");
      b->setPopupMode(QToolButton::MenuButtonPopup);
      b->setCheckable(true);b->setFocusPolicy(Qt::StrongFocus);
      b->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
      auto menu=new QMenu(b);
      for(int i:f.ids)menu->addAction(toolIcon(i),names[i],tools[i],&QPushButton::click);
      b->setMenu(menu);
      connect(b,&QToolButton::clicked,this,[this,family=&f]{tools[family->current]->click();});
      int saved=cfg.value("family/"+f.name,-1).toInt();
      choose(f,f.ids.contains(saved)?saved:f.ids.first());
      bar->insertWidget(bar->indexOf(tools[f.ids.first()]),b);
    }
  }
  void paletteDialog(){
    QList<Commands::Item> entries;
    std::function<void(QMenu*,QString)> collect=[&](QMenu *menu,QString group){
      for(auto a:menu->actions()){
        if(!a->isEnabled() || a->isSeparator() || a->objectName()=="searchCommands")continue;
        if(a->menu()){collect(a->menu(),a->text().remove('&'));continue;}
        auto label=a->text().remove('&');
        if(a->isCheckable() && !a->actionGroup())label=(a->isChecked()?"Desactivar ":"Activar ")+label;
        entries.append({group,label,a->shortcut().toString(),[a]{a->trigger();}});
      }
    };
    for(auto group:mainMenu->actions())if(group->menu())collect(group->menu(),group->text().remove('&'));
    if(!canvas->doc().image.isNull())for(int i=0;i<tools.size();++i)
      entries.append({"Herramientas",names[i],keyFor(i),[this,i]{tools[i]->click();}});
    for(auto b:findChildren<QPushButton*>()){
      auto key=b->property("commandKeys").toString();
      if(key.isEmpty() || !b->isEnabled() || (canvas->doc().image.isNull() && documentButtons.contains(b)))continue;
      auto name=b->accessibleName();
      if(name=="+")name="Ampliar";
      if(name=="−")name="Reducir";
      entries.append({"Editor",name,key,[b]{b->click();}});
    }
    entries.append({"Grabación","Abrir Studio","Ctrl+Shift+R",[this]{showStudio();}});
    Commands::open(this,entries,cfg);
  }
  void applyAppearance() {
    canvas->snapping=cfg.value("guides",true).toBool();
    canvas->grid=cfg.value("grid",true).toBool();
    canvas->update();
    int px = qBound(16,cfg.value("icons", 20).toInt(),32);
    bool labels = cfg.value("labels", false).toBool();
    for (int i = 0; i < tools.size(); i++) {
      auto b = tools[i];
      auto key=keyFor(i);
      toolKeys.at(i)->setKey(QKeySequence(key));
      b->setToolTip(names[i]+(key.isEmpty()?QString():" · "+key));
      b->setText(labels ? names[i] : QString());
      b->setIconSize(QSize(px, px));
      b->setObjectName("tool");
      b->setStyleSheet(labels ? "text-align:left;padding:5px 9px" : "padding:6px");
    }
    bool grouped=cfg.value("groupTools",true).toBool();
    auto enabled=[this](int i){return i==Move || cfg.value("toolbar/tool"+QString::number(i),true).toBool();};
    for(int i=0;i<tools.size();++i)tools[i]->setVisible(enabled(i));
    for(auto rule:rules)rule->setVisible(!grouped);
    int widest=0;
    for(auto &f:families){
      auto b=f.button;
      QList<int> visible;
      for(int i:f.ids){
        tools[i]->setVisible(!grouped && enabled(i));
        b->menu()->actions()[f.ids.indexOf(i)]->setVisible(enabled(i));
        if(enabled(i))visible<<i;
      }
      if(!visible.isEmpty() && !visible.contains(f.current))choose(f,visible.first());
      b->setVisible(grouped && !visible.isEmpty());
      b->setIconSize(QSize(px,px));
      b->setToolButtonStyle(labels?Qt::ToolButtonTextBesideIcon:Qt::ToolButtonIconOnly);
      int width=px+36;
      for(int i:f.ids)if(labels)width=qMax(width,px+46+fontMetrics().horizontalAdvance(names[i]));
      b->setMinimumSize(width,qMax(40,px+14));
      b->setAccessibleDescription("Abre el menú para elegir otra herramienta del grupo.");
      if(grouped)widest=qMax(widest,width);
      choose(f,f.current);
      b->setChecked(canvas->tool==f.current);
    }
    for(auto b:tools) {
      b->ensurePolished();
      widest=qMax(widest,b->sizeHint().width());
    }
    removeButton->setObjectName("tool");
    removeButton->setText(labels?"Eliminar":QString());
    removeButton->setIcon(labels?QIcon():toolIcon(22));
    removeButton->setAccessibleName("Eliminar");
    widest=qMax(widest,removeButton->sizeHint().width());
    auto rail=toolArea->widget();
    if(rail) {
      rail->ensurePolished();
      rail->layout()->invalidate();
      widest=qMax(widest,rail->minimumSizeHint().width());
    }
    toolArea->setFixedWidth(widest+style()->pixelMetric(QStyle::PM_ScrollBarExtent)+12);
  }
  void settingsDialog() {
    QDialog d(this);
    auto root=Dialogs::root(d,"Preferencias",665,464);
    auto pages=new QTabWidget;
    root->addWidget(pages,1);
    auto editor=Dialogs::page(pages,"Editor");
    auto capture=Dialogs::page(pages,"Captura");
    auto text=Dialogs::page(pages,"Texto y OCR");
    auto spin=[](int lo,int hi,int value,QString unit){
      auto field=new QSpinBox;
      field->setRange(lo,hi);field->setSuffix(unit);field->setValue(value);
      return field;
    };
    auto check=[](QVBoxLayout *page,QString title,bool state){
      auto field=new QCheckBox(title);
      field->setChecked(state);
      page->addWidget(field);
      return field;
    };
    auto hotkeys=Dialogs::page(pages,"Atajos");
    hotkeys->addWidget(Dialogs::label("Con el foco en el lienzo, pulsa una letra para elegir herramienta. Cada letra se puede usar una sola vez."));
    auto keyForm=Dialogs::form(hotkeys);
    QList<QComboBox*> combos;
    for(int i=0;i<Picture;i++){
      auto cb=new QComboBox;
      cb->addItem("Sin atajo",QString());
      for(char ch='A';ch<='Z';++ch){
        QString letter=QString(QChar::fromLatin1(ch));
        cb->addItem(letter,letter);
      }
      cb->setCurrentIndex(qMax(0,cb->findData(keyFor(i))));
      keyForm->addRow(names[i],cb);
      combos<<cb;
    }
    button(hotkeys,"Restablecer atajos",[this,combos]{
      for(int i=0;i<combos.size();++i) combos[i]->setCurrentIndex(combos[i]->findData(defaultKeys.mid(i,1)));
    })->setAutoDefault(false);
    auto icon=spin(16,32,cfg.value("icons",20).toInt()," px");
    auto width=spin(1,36,cfg.value("width",6).toInt()," px");
    auto gap=spin(0,500,cfg.value("gap",16).toInt()," px");
    auto form=Dialogs::form(editor);
    form->addRow("Tamaño de iconos",Dialogs::slider(*icon,"Tamaño de iconos"));
    auto labels=check(editor,"Mostrar nombres de herramientas",cfg.value("labels",false).toBool());
    auto grid=check(editor,"Mostrar cuadrícula de puntos",canvas->grid);
    auto guides=check(editor,"Ajustar a guías al mover",canvas->snapping);
    auto sample=new QHBoxLayout;
    editor->addLayout(sample);
    auto group=new QButtonGroup(&d);
    for(int t:{Move,Arrow,Box,Text}){
      auto b=new QPushButton(toolIcon(t),names[t]);
      b->setAccessibleName(names[t]);
      b->setToolTip(names[t]);
      b->setFocusPolicy(Qt::NoFocus);
      b->setAutoDefault(false);
      b->setCheckable(true);
      b->setChecked(t==Move);
      b->setObjectName("tool");
      group->addButton(b);
      sample->addWidget(b);
      auto show=[=,this]{b->setIconSize({icon->value(),icon->value()});b->setText(labels->isChecked()?names[t]:QString());};
      connect(labels,&QCheckBox::toggled,b,show);
      connect(icon,&QSpinBox::valueChanged,b,show);
      show();
    }
    sample->addStretch();
    editor->addWidget(Dialogs::label("Anotación y composición","subhead"));
    auto drawing=Dialogs::form(editor);
    drawing->addRow("Grosor al iniciar",width);
    drawing->addRow("Espacio entre imágenes",gap);
    editor->addStretch();
    auto marker=new QComboBox;
    marker->addItems({"Cruz","Cuadrado","Cruz y cuadrado"});
    marker->setCurrentIndex(qBound(0,cfg.value("loupeMarker",0).toInt(),2));
    auto wait=spin(0,60,delay->value()," s");
    auto grab=Dialogs::form(capture);
    grab->addRow("Retardo",wait);
    grab->addRow("Mira de la lupa",marker);
    auto select=check(capture,"Seleccionar región al capturar",region->isChecked());
    capture->addWidget(Dialogs::label("Durante la selección, pulsa X para cambiar la mira y M para mostrar u ocultar la lupa."));
    capture->addWidget(Dialogs::label("Elige el monitor y el método de captura en la flecha junto a Capturar."));
    capture->addStretch();
    auto lens=check(text,"Iniciar Lens en modo Rectángulo",cfg.value("lens/rectangle",true).toBool());
    auto join=check(text,"Unir líneas de cada zona",cfg.value("lens/join",false).toBool());
    auto enlarge=check(text,"Ampliar la imagen antes del OCR",cfg.value("text/large",false).toBool());
    text->addWidget(Dialogs::label("Lens recuerda el último modo utilizado. Selecciona varias etiquetas con Ctrl y arrastrar."));
    text->addWidget(Dialogs::label("Reconocimiento local","subhead"));
    auto engines=button(text,"Configurar motores e idiomas…",[this,&d]{TextTools::engines(&d,cfg);});
    engines->setAutoDefault(false);
    text->addWidget(Dialogs::label("Los cambios de motores se guardan en su propia ventana."));
    text->addStretch();
    auto buttons=Dialogs::footer(d,root,"Guardar",false);
    connect(buttons,&QDialogButtonBox::accepted,&d,[&]{
      QMap<QString,int> used;
      for(int i=0;i<combos.size();++i){
        auto key=combos[i]->currentData().toString();
        if(key.isEmpty()) continue;
        if(used.contains(key)){
          pages->setCurrentWidget(pages->widget(3));
          combos[i]->setFocus();
          QMessageBox::information(&d,"Atajo repetido",key+" está asignada a "+names[used[key]]+" y "+names[i]+". Elige otra letra.");
          return;
        }
        used[key]=i;
      }
      d.accept();
    });
    if(!d.exec()) return;
    for(int i=0;i<combos.size();++i) cfg.setValue(QString("keys/%1").arg(i),combos[i]->currentData());
    cfg.setValue("guides",guides->isChecked());
    cfg.setValue("loupeMarker",marker->currentIndex());
    cfg.setValue("icons",icon->value());
    cfg.setValue("labels",labels->isChecked());
    cfg.setValue("gap",gap->value());
    cfg.setValue("width",width->value());
    cfg.setValue("grid",grid->isChecked());
    cfg.setValue("lens/rectangle",lens->isChecked());
    cfg.setValue("lens/join",join->isChecked());
    cfg.setValue("text/large",enlarge->isChecked());
    delay->setValue(wait->value());
    region->setChecked(select->isChecked());
    applyAppearance();
  }
  void numbers() {
    if (canvas->doc().image.isNull())
      return;
    QDialog d(this);
    auto root=Dialogs::root(d,"Numeración de pasos",440,240);
    auto &form=*Dialogs::form(root);
    QComboBox format;
    format.addItems({"1, 2, 3…", "A, B, C…"});
    format.setCurrentIndex(canvas->doc().letters);
    QSpinBox first;
    first.setRange(1, 999);
    first.setValue(canvas->doc().first);
    form.addRow("Secuencia", &format);
    form.addRow("Posición inicial", &first);
    auto example=Dialogs::label({},"subhead");
    root->addWidget(example);
    auto showSample=[&]{
      Page p;
      p.first=first.value();p.letters=format.currentIndex()==1;
      example->setText(p.label(0)+"      "+p.label(1)+"      "+p.label(2));
    };
    connect(&format,&QComboBox::currentIndexChanged,&d,showSample);
    connect(&first,&QSpinBox::valueChanged,&d,showSample);
    showSample();
    root->addStretch();
    Dialogs::footer(d,root,"Aplicar");
    if (d.exec())
      canvas->numbering(first.value(), format.currentIndex() == 1);
  }
  void colorDialog() {
    auto &doc = canvas->doc();
    if (doc.image.isNull()) {
      info("Abre una imagen para ajustar su fondo.");
      return;
    }
    QDialog d(this);
    auto root=Dialogs::root(d,"Ajustes de color",640,530);
    Dialogs::Preview preview;
    root->addWidget(&preview,1);
    auto &form=*Dialogs::form(root);
    Canvas mini;
    mini.load({doc.image.scaled(480, 260, Qt::KeepAspectRatio,
                                Qt::SmoothTransformation),
               {}});
    QSpinBox b, c, s;
    for (auto spin : {&b, &c, &s}) {
      spin->setRange(-100, 100);
      spin->setSuffix(" %");
    }
    b.setValue(doc.brightness);
    c.setValue(doc.contrast);
    s.setValue(doc.saturation);
    form.addRow("Brillo", Dialogs::slider(b,"Brillo"));
    form.addRow("Contraste", Dialogs::slider(c,"Contraste"));
    form.addRow("Saturación", Dialogs::slider(s,"Saturación"));
    QCheckBox compare("Ver original");
    root->addWidget(&compare);
    auto updateSample = [&] {
      mini.colors(b.value(), c.value(), s.value());
      preview.display(compare.isChecked()?mini.doc().image:mini.renderImage());
    };
    updateSample();
    for (auto spin : {&b, &c, &s})
      connect(spin, &QSpinBox::valueChanged, &d, updateSample);
    connect(&compare,&QCheckBox::toggled,&d,updateSample);
    auto &buttons=*Dialogs::footer(d,root,"Aplicar");
    auto reset = buttons.addButton("Restablecer", QDialogButtonBox::ResetRole);
    connect(reset, &QPushButton::clicked, &d, [&] {
      b.setValue(0);
      c.setValue(0);
      s.setValue(0);
    });
    if (d.exec())
      canvas->colors(b.value(), c.value(), s.value());
  }
  QCheckBox *shown=new QCheckBox("Visible"), *locked=new QCheckBox("Bloquear");
  QSpinBox *opacity=new QSpinBox;
  QLineEdit *titleEdit=new QLineEdit;
  void applyLayer(){
    canvas->layer(canvas->selected,shown->isChecked(),locked->isChecked(),
                  opacity->value(),titleEdit->text());
  }
  void arrangeDialog(){
    if(!layers->count()){info("Añade objetos al lienzo primero.");return;}
    QDialog d(this);
    auto &layout=*Dialogs::root(d,"Organizar capas",510,470);
    QLabel note("Marca las capas que quieras organizar. Para mover un grupo, arrastra uno de sus objetos con Mover.");
    note.setWordWrap(true);
    layout.addWidget(&note);
    QListWidget list;
    for(int row=0;row<layers->count();++row){
      auto item=new QListWidgetItem(layers->item(row)->text(),&list);
      const auto &m=canvas->doc().marks.at(layers->count()-1-row);
      item->setCheckState(!m.locked && m.type!=Cover && canvas->selection().contains(layers->count()-1-row)?Qt::Checked:Qt::Unchecked);
      if(m.locked || m.type==Cover) item->setFlags(Qt::NoItemFlags);
    }
    layout.addWidget(&list);
    QComboBox action;
    action.addItems({"Alinear a la izquierda","Centrar en horizontal","Alinear a la derecha",
      "Alinear arriba","Centrar en vertical","Alinear abajo","Igualar espacios horizontales",
      "Igualar espacios verticales","Agrupar para mover","Desagrupar"});
    layout.addWidget(&action);
    auto count=Dialogs::label("");
    layout.addWidget(count);
    auto &buttons=*Dialogs::footer(d,&layout,"Aplicar",false);
    auto validate=[&]{
      int n=0;
      for(int i=0;i<list.count();++i) if(list.item(i)->checkState()==Qt::Checked) ++n;
      int op=action.currentIndex(),min=op==9?1:op==6||op==7?3:2;
      count->setText(QString("Capas seleccionadas: %1. Mínimo necesario: %2.").arg(n).arg(min));
      buttons.button(QDialogButtonBox::Ok)->setEnabled(n>=min);
    };
    connect(&list,&QListWidget::itemChanged,&d,validate);
    connect(&action,&QComboBox::currentIndexChanged,&d,validate);
    validate();
    connect(&buttons,&QDialogButtonBox::accepted,&d,[&]{
      QList<int> ids;
      for(int row=0;row<list.count();++row)
        if(list.item(row)->flags().testFlag(Qt::ItemIsEnabled) && list.item(row)->checkState()==Qt::Checked)
          ids<<list.count()-1-row;
      if(canvas->arrange(ids,action.currentIndex())) d.accept();
      else QMessageBox::information(&d,"Organizar","Selecciona dos capas visibles sin agrupar o tres con espacio suficiente para distribuir. Para desagrupar basta un miembro de un grupo desbloqueado.");
    });

    d.exec();
  }
  void frameDialog(){
    if(canvas->doc().image.isNull()){info("Abre una captura primero.");return;}
    QDialog d(this);
    auto root=Dialogs::root(d,"Marco degradado",580,515);
    Dialogs::Preview preview;
    root->addWidget(&preview,1);
    auto &form=*Dialogs::form(root);
    QSpinBox margin;
    margin.setRange(0,300);
    margin.setSuffix(" px");
    margin.setValue(canvas->doc().margin);
    margin.setSpecialValueText("Sin marco");
    form.addRow("Margen",Dialogs::slider(margin,"Margen"));
    QColor a=canvas->doc().start,b=canvas->doc().end;
    auto original=canvas->renderImage();
    auto old=canvas->doc().margin;
    if(old) original=original.copy(QRect(QPoint(old,old),canvas->doc().image.size()));
    auto size=original.size();
    if(original.width()>720 || original.height()>400)
      original=original.scaled(720,400,Qt::KeepAspectRatio,Qt::SmoothTransformation);
    auto updatePreview=[&]{
      int k=qRound(margin.value()*original.width()/double(qMax(1,size.width())));
      QImage out(original.size()+QSize(k*2,k*2),QImage::Format_ARGB32_Premultiplied);
      QPainter painter(&out);
      QLinearGradient g(0,0,out.width(),out.height());
      g.setColorAt(0,a);g.setColorAt(1,b);
      painter.fillRect(out.rect(),g);
      painter.drawImage(k,k,original);
      painter.end();
      preview.display(out);
    };
    connect(&margin,&QSpinBox::valueChanged,&d,updatePreview);
    updatePreview();
    auto swatch=[&](QString label,QColor &c){
      auto btn=new QPushButton(c.name());
      auto paint=[btn,&c,&updatePreview]{
        updatePreview();
        btn->setText(c.name());
        btn->setStyleSheet("background:"+c.name()+";color:"+(c.lightness()>130?"black":"white"));
      };
      paint();
      connect(btn,&QPushButton::clicked,&d,[&d,&c,paint]{
        auto choice=QColorDialog::getColor(c,&d);
        if(choice.isValid()){c=choice;paint();}
      });
      form.addRow(label,btn);
    };
    swatch("Arriba a la izquierda",a);
    swatch("Abajo a la derecha",b);
    Dialogs::footer(d,root,"Aplicar");
    if(d.exec()) canvas->backdrop(margin.value(),a,b);
  }
  void combine() {
    auto paths = QFileDialog::getOpenFileNames(
        this, "Añadir imágenes", {},
        "Imágenes (*.png *.jpg *.jpeg *.bmp *.webp *.heic *.heif)");
    if (paths.isEmpty())
      return;
    QStringList modes = {"Superponer", "Añadir a la derecha", "Añadir debajo"};
    QDialog d(this);
    auto root=Dialogs::root(d,"Composición",500,340);
    auto form=Dialogs::form(root);
    QComboBox mode;
    mode.addItems(modes);mode.setCurrentIndex(2);
    QSpinBox spacing;
    spacing.setRange(0,500);spacing.setSuffix(" px");
    spacing.setValue(cfg.value("gap",16).toInt());
    form->addRow("Colocación",&mode);
    form->addRow("Separación",&spacing);
    connect(&mode,&QComboBox::currentIndexChanged,&d,[&](int i){spacing.setEnabled(i!=0);});
    auto files=new QListWidget;
    files->setAccessibleName("Orden de las imágenes");
    files->setDragDropMode(QAbstractItemView::InternalMove);
    for(const auto &file:paths){
      auto item=new QListWidgetItem(QFileInfo(file).fileName(),files);
      item->setData(Qt::UserRole,file);
      item->setToolTip(file);
    }
    root->addWidget(Dialogs::label("Arrastra los archivos para cambiar el orden."));
    root->addWidget(files,1);
    Dialogs::footer(d,root,"Añadir");
    if(!d.exec()) return;
    paths.clear();
    for(int i=0;i<files->count();++i) paths<<files->item(i)->data(Qt::UserRole).toString();
    for (auto &path : paths) {
      QString error;
      if (!canvas->insertImage(Formats::read(path,error),mode.currentIndex(),spacing.value())) {
        QMessageBox::warning(this, "Composición",
                             "No se pudo añadir " + path +
                                 " · "+error+" Comprueba el formato y el límite de 32 "
                                 "megapíxeles al ampliar el lienzo.");
        break;
      }
    }
  }
  using Fn = std::function<void()>;
  QPushButton *button(QBoxLayout *row, QString title, Fn fn,
                      QString keys = {}) {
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
  void info(QString s) {
    if(canvas->doc().image.isNull()){
      homeHint->setText(s);
      homeTimer.start(6000);
    }else statusBar()->showMessage(s,8000);
  }
  bool confirm() {
    if (!dirty)
      return true;
    auto r = QMessageBox::question(
        this, "Proyecto modificado",
        "¿Guardar el proyecto editable antes de continuar?",
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
        QMessageBox::Save);
    return r == QMessageBox::Discard || (r == QMessageBox::Save && save(true));
  }
  bool exportImage(const QImage &im){
    if(im.isNull()){info("Abre una imagen para exportarla");return false;}
    QStringList filters={"PNG (*.png)","JPEG (*.jpg *.jpeg)","WebP (*.webp)","PDF (*.pdf)"};
    QStringList extensions={"png","jpg","webp","pdf"};
    QString filter=filters.at(qBound(0,cfg.value("export/format",0).toInt(),3));
    auto path=QFileDialog::getSaveFileName(this,"Exportar imagen",
      "Captura-"+QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss"),filters.join(";;"),&filter);
    if(path.isEmpty())return false;
    auto ext=QFileInfo(path).suffix().toLower();
    if(ext=="jpeg") ext="jpg";
    if(!extensions.contains(ext)){
      ext=extensions.at(qMax(0,filters.indexOf(filter)));
      path+="."+ext;
      if(QFile::exists(path) && QMessageBox::question(this,"Exportar","¿Reemplazar "+path+"?",
           QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return false;
    }
    QSaveFile f(path);
    if(!f.open(QIODevice::WriteOnly) || !Formats::write(f,im,ext) || !f.commit()){
      QMessageBox::warning(this,"Exportar","No se pudo guardar "+path+". Comprueba el formato, el tamaño y los permisos.");
      return false;
    }
    cfg.setValue("export/format",int(extensions.indexOf(ext)));
    info("Exportado a "+path);
    return true;
  }
  bool save(bool project) {
    if (canvas->doc().image.isNull()){info("Captura, abre o pega una imagen antes de guardar.");return false;}
    if(canvas->inGesture()){
      info("Termina el arrastre antes de guardar.");
      return false;
    }
    if(!project)return exportImage(canvas->renderImage());
    auto path=QFileDialog::getSaveFileName(this,"Guardar proyecto con originales",
      "Captura-"+QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss")+".docap","Proyecto (*.docap)");
    if(path.isEmpty())return false;
    auto target=ProjectPath::output(path);
    if (target != path && QFile::exists(target) &&
        QMessageBox::question(this, "Guardar", "¿Reemplazar " + target + "?",
                              QMessageBox::Yes | QMessageBox::No,
                              QMessageBox::No) != QMessageBox::Yes)
      return false;
    path = target;
    const auto revision=canvas->doc().revision;
    const auto data=canvas->project();
    // Validate with the same decoder before replacing an existing project.
    Canvas check;
    if(data.isEmpty() || !check.restore(data)){
      QMessageBox::warning(this,"Guardar proyecto",
          "No se pudo validar el proyecto. El límite de guardado es 256 MiB. "
          "Reduce las imágenes o guarda una copia exportada. El archivo anterior se conserva.");
      return false;
    }
    QSaveFile f(path);
    bool ok = f.open(QIODevice::WriteOnly) && f.write(data)==data.size();
    if (!ok || !f.commit()) {
      QMessageBox::warning(this, "Guardar", "No se pudo escribir el archivo.");
      return false;
    }
    discardSnapshots();
    if(!restoredFrom.isEmpty()){
      auto prefix=QFileInfo(restoredFrom).completeBaseName().section('-',0,1)+"-";
      for(auto old:recovery.available())
        if(QFileInfo(old).fileName().startsWith(prefix) && QFileInfo(old).absoluteFilePath()!=QFileInfo(path).absoluteFilePath())QFile::remove(old);
      restoredFrom.clear();
    }
    savedRevision=revision;
    dirty = false;
    sync();
    info("Proyecto editable guardado con originales · " + path);
    return true;
  }
  void openPdf(QString path = {}) {
    if (path.isEmpty())
      path = QFileDialog::getOpenFileName(this, "Abrir PDF", {}, "PDF (*.pdf)");
    if (path.isEmpty())
      return;
    auto img = PdfView::open(this, cfg, path);
    if (!img.isNull() && confirm())
      canvas->load({img, {}});
  }
  void open(QString path = {}) {
    if(path.isEmpty())path = QFileDialog::getOpenFileName(
        this, "Abrir", {},
        "Imagen, PDF o proyecto (*.pdf *.docap *.docacap *.png *.jpg "
        "*.jpeg *.bmp *.webp *.heic *.heif);;Todos (*)");
    if (path.endsWith(".pdf", Qt::CaseInsensitive)) {
      openPdf(path);
      return;
    }
    if (path.isEmpty() || !confirm())
      return;
    if (ProjectPath::accepts(path)) {
      QFile f(path);
      if (!f.open(QIODevice::ReadOnly) || f.size()>Canvas::maxRecoveryBytes) {
        info("No se puede leer el proyecto o supera el límite de recuperación de 512 MiB.");
        return;
      }
      if(f.size()>Canvas::maxProjectBytes && QMessageBox::question(this,"Recuperar proyecto",
          "Este proyecto supera 256 MiB. La recuperación puede consumir mucha memoria. "
          "¿Intentar abrirlo para guardar una copia reducida?",QMessageBox::Yes|QMessageBox::No,
          QMessageBox::No)!=QMessageBox::Yes)return;
      if (!canvas->restore(f.read(qMin(f.size(),Canvas::maxRecoveryBytes)+1))) {
        info("Proyecto no válido o incompatible. Se conserva el documento actual.");
        return;
      }
      info("Proyecto abierto: "+path);
    } else {
      QString error;
      auto im = Formats::read(path,error);
      if (im.isNull()) {
        QMessageBox::warning(this,"Abrir",error);
        return;
      }
      canvas->load({im, {}});
    }
    savedRevision=canvas->doc().revision;
    dirty = false;
    sync();
  }
  void sync() {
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
    QSignalBlocker block(layers);
    QStringList rows;
    int n = 0;
    for (auto &m : doc.marks) {
      auto title = names[m.type];
      if (m.type == Step && m.visible && m.opacity)
        title += " " + doc.label(n++);
      if (m.type == Text || m.type == Bubble)
        title += " · " + m.text.left(24);
      if(!m.name.isEmpty()) title=m.name;
      if(m.group) title=QString("G%1 · ").arg(m.group)+title;
      if(m.locked) title="Bloqueada · "+title;
      if(!m.visible) title="Oculta · "+title;
      else if(m.opacity!=100) title+=QString(" · %1%").arg(m.opacity);
      rows.prepend(title);
    }
    while(layers->count()>rows.size()) delete layers->takeItem(layers->count()-1);
    for(int i=0;i<rows.size();++i){
      if(i>=layers->count()) layers->addItem(rows[i]);
      else layers->item(i)->setText(rows[i]);
      layers->item(i)->setToolTip(rows[i]);
    }
    layers->setCurrentRow(canvas->selected<0?-1:int(doc.marks.size())-1-canvas->selected);
    if (!doc.image.isNull())
      statusBar()->showMessage(
          QString(doc.marks.size()==1?"%1 × %2 px    ·    %3 objeto    ·    %4":"%1 × %2 px    ·    %3 objetos    ·    %4")
              .arg(doc.image.width())
              .arg(doc.image.height())
              .arg(doc.marks.size())
              .arg(names[canvas->tool]));
  }
  void monitors() {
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

public:
  enum Request { Normal, Repeat, ActiveWindow, ChooseWindow, Popup, Element, Scrolling };
  Request request=Normal;
  static QIcon brandIcon(QString name){
    QIcon result;
    for(int n:{16,20,22,24,32,40,48,64,96,128,256})
      result.addFile(QString(":/ui/brand/%1%2.png").arg(name).arg(n),QSize(n,n));
    return result;
  }
  Editor(bool testing = false, Capture *keysOwner=nullptr,std::shared_ptr<Recovery> shared={})
    :recoveryOwner(shared?shared:std::make_shared<Recovery>(folder()+"/recovery")),recovery(*recoveryOwner) {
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
    captures->addAction("Seleccionar región…",this,[this]{take(true);});
    captures->addAction("Repetir última región",QKeySequence("Ctrl+Shift+E"),this,[this]{take(true,false,false,Repeat);});
    captures->addAction("Con desplazamiento…",this,[this]{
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
    captures->addAction("Todas las pantallas",this,[this]{take(false,false,true);});
    captures->addSeparator();
    if(!Capture::portal() || Capture::kdeDirect())
      captures->addAction("Ventana activa",this,[this]{take(false,false,false,ActiveWindow);});
    captures->addAction(Capture::portal() && !Capture::kdeDirect()?"Selector del sistema…":"Elegir ventana…",this,[this]{take(false,false,false,ChooseWindow);});
    captures->addAction("Menú emergente · mínimo 3 s",this,[this]{take(true,false,true,Popup);});
    captures->addAction("Elemento de interfaz…",this,[this]{take(true,false,true,Element);});
    captures->addSeparator();
    captures->addAction("Opciones de captura…",options,&QDialog::exec);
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
    file->addAction("Preferencias…",this,[this]{settingsDialog();});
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
    file->addAction("Guardar proyecto…",QKeySequence("Ctrl+S"),this,[this]{save(true);});
    Header::decorate(copyBtn,Header::Copy,true);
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
    auto grabRoot=Dialogs::root(*options,"Opciones de captura",435,430);
    auto grabScroll=new QScrollArea;
    grabRoot->addWidget(grabScroll,1);
    auto box=Dialogs::scroll(grabScroll);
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
      int saved=cfg.value("linuxCapture",Capture::Desktop).toInt();
      waylandMode->setCurrentIndex(qMax(0,waylandMode->findData(saved==Capture::Quick?Capture::Desktop:saved)));
      updateMode();
      connect(waylandMode,&QComboBox::currentIndexChanged,this,[this,updateMode]{
        cap.stopRapid();
        lastRect={};
        int mode=waylandMode->currentData().toInt();
        if(mode!=Capture::Quick) cfg.setValue("linuxCapture",mode);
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
          cfg.value(pair.second, pair.first != cursor).toBool());
      connect(pair.first, &QCheckBox::toggled, this,
              [this, pair](bool v) { cfg.setValue(pair.second, v); });
    }
    auto keys = new QComboBox;
    keys->addItems({"Ctrl + Mayús + 7", "Impr Pant", "Ctrl + Impr Pant",
                    "Mayús + Impr Pant", "Ctrl + Alt + C"});
    keys->setCurrentIndex(qBound(0, cfg.value("keyIndex", 0).toInt(), 4));
    box->addWidget(keys);
    if(!Capture::portal()){
      auto operation=new QComboBox;
      operation->setAccessibleName("Acción del atajo global");
      operation->addItems({"Captura habitual","Repetir última región","Ventana activa","Elegir ventana","Menú emergente","Elemento de interfaz"});
      operation->setCurrentIndex(qBound(0,cfg.value("captureAction",0).toInt(),int(Element)));
      connect(operation,&QComboBox::currentIndexChanged,this,[this](int i){cfg.setValue("captureAction",i);});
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
    choice(0,"Región","Delimitar una zona de la pantalla",[this]{take(true);});
    choice(1,"Ventana","Elegir una ventana o usar el selector del sistema",[this]{take(false,false,false,ChooseWindow);});
    choice(2,"Escritorio","Capturar todas las pantallas",[this]{take(false,false,true);});
    modes->addStretch();landing->addLayout(modes);
    landing->addSpacing(24);
    auto tip=homeHint;
    tip->setTextFormat(Qt::PlainText);
    const QString guide="Arrastra una imagen, PDF o .docap  ·  Abrir Ctrl+O  ·  Pegar Ctrl+V";
    tip->setText(guide);
    homeTimer.setSingleShot(true);
    connect(&homeTimer,&QTimer::timeout,tip,[tip,guide]{tip->setText(guide);});
    tip->setObjectName("hint");tip->setWordWrap(true);tip->setAlignment(Qt::AlignCenter);
    landing->addWidget(tip);landing->addStretch(6);
    v->addWidget(home,1);
    v->addWidget(panels,1);
    panels->setup(view,testing);
    setupAppearance(view,top);
    file->addAction("Recuperar trabajo…",this,[this]{recover();});
    file->addAction("Recuperación automática…",this,[this]{recoveryOptions();});
    connect(&recoveryTimer,&QTimer::timeout,this,[this]{
      if(dirty && !canvas->inGesture())recovery.snapshot(canvas->doc());
    });
    connect(canvas,&Canvas::replaced,this,[this]{discardSnapshots();restoredFrom.clear();});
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
        pending = 0;
        busy = false;
        reveal();
        info(msg);
        return;
      }
      img.setDevicePixelRatio(1);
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
        busy = false;
        reveal();
        info("Selección cancelada");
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
    file->addAction("Salir",QKeySequence("Ctrl+Q"),this,[this]{exitApplication();});
    for(auto menu:mainMenu->findChildren<QMenu*>())
      for(auto a:menu->actions())if(!a->shortcut().isEmpty())addAction(a);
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
                cfg.setValue("keyIndex", index);
                activate(shortcut->isChecked());
              });
      activate(shortcut->isChecked());
    }
    view->addAction("Ocultar en la bandeja",this,[this]{background();});
  }
  void hotkeyAction(){
    if(series){
      if(!qApp->activeModalWidget()){
        stopSeries=true;
        if(!sampling)reviewSeries("Captura detenida.",true);
      }
      return;
    }
    auto kind=Request(qBound(0,cfg.value("captureAction",0).toInt(),int(Element)));
    take(kind==Normal?region->isChecked():kind==Popup || kind==Element,false,kind==Popup || kind==Element,kind);
  }
  bool checkInterface() {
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
    for(auto button:home->findChildren<QAbstractButton*>())
      if(button->height()<130 || !home->rect().contains(button->geometry()))return false;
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
  std::optional<ScrollShot::Series> series;
  QTimer nextFrame;
  int idleFrames=0,samples=0;
  bool sampling=false,stopSeries=false;
  void sampleFrame(){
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
  void reviewSeries(QString reason,bool resume){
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
      busy=false;
      reveal();
      if(choice==ScrollShot::Edit)loadCapture(image,"Captura con desplazamiento");
      else info("Captura cancelada");
      return;
    }
  }
  void appendFrame(const QImage &frame){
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
  QCheckBox *refresh = nullptr;
  int pending = 0;
  QPointer<QScreen> target,lastTarget;
  int lastMode=Capture::Automatic;
  QString lastOutput;
  bool lastCursor=false;
  QRect lastRect;
  QSize lastSize;
  QByteArray lastSource;
  int activeMode=Capture::Automatic;
  QByteArray captureSource() const {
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
  void deliver(int action, QImage img, QString msg) {
    busy = false;
    reveal();
    if (action == Region::Copy) {
      qApp->clipboard()->setImage(img);
      info("Región copiada");
      return;
    }
    if (action == Region::Pin) {
      (new PinWindow(img))->show();
      return;
    }
    if (action == Region::QuickText) {
      if (TextTools::quickCopy(this, cfg, img))
        info("Texto reconocido y copiado al portapapeles");
      return;
    }
    if (action == Region::Ocr || action == Region::Lens) {
      TextTools::recognize(this, cfg, img, action == Region::Lens);
      return;
    }
    if(action==Region::Save){exportImage(img);return;}
    if (confirm()) loadCapture(img,msg);
  }
  void loadCapture(const QImage &img,const QString &msg){
    canvas->load({img, {}});
    if(!msg.isEmpty())info(msg);
  }
  bool afterCrop = false, quickRegion = false;
  void showStudio(bool quick=false){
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
  void reveal() {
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
  int mode() const {
    return waylandMode?waylandMode->currentData().toInt():
      (screens->currentIndex()==0?Capture::Desktop:Capture::Automatic);
  }
  void take(bool crop, bool quick = false, bool desktop=false, Request kind=Normal) {
    if(studio){
      if(!studio->property("canReturn").toBool()){showStudio();return;}
      studio->reject();
      if(studio) return;
    }
    if (busy || QApplication::activeModalWidget())
      return;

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
    QTimer::singleShot(300 + 1000 * wait, this, [this,desktop,kind] {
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
      cap.grab(target,kind!=Scrolling && cursor->isChecked(),activeMode);
    });
  }
  bool studioToTray=false;
  bool exiting=false;
  bool eventFilter(QObject *obj,QEvent *event) override {
    if(studio && obj==studio && event->type()==QEvent::Close)
      studioToTray=studio->property("canReturn").toBool();
    return QMainWindow::eventFilter(obj,event);
  }
  virtual bool trayAvailable() const {
    return simulatedTray || (tray && tray->isVisible() && QSystemTrayIcon::isSystemTrayAvailable());
  }
  void background(){
    if(trayAvailable()){
      hide();
      if(suspend)QTimer::singleShot(0,this,suspend);
    }
    else showMinimized();
  }
  void exitApplication(){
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
  void closeEvent(QCloseEvent *e) override {
    if(exiting){e->accept();return;}
    e->ignore();
    if(studio){showStudio();return;}
    background();
  }
};
static void prepareEditor(){
  auto &app=*qApp;
  if(app.property("editorPrepared").toBool())return;
  app.setProperty("editorPrepared",true);
  app.setStyle("Fusion");
  QFont ui;
  ui.setFamilies({"Inter","Noto Sans","Segoe UI","DejaVu Sans"});
  app.setFont(ui);
  Theme::apply(QSettings(folder()+"/capture.ini",QSettings::IniFormat).value("appearance/theme",0).toInt());
}
static QByteArray launchCommand(const QStringList &args,bool running){
  for(const auto &name:{"editor","show","studio","record","ocr","region","repeat",
                        "element","menu","window","active-window","capture","desktop","tray"})
    if(args.contains(QStringLiteral("--")+QLatin1String(name)))
      return QByteArray(name)=="editor"?QByteArray("show"):QByteArray(name);
  return running?"show":"tray";
}
#include "resident.h"
int main(int argc, char **argv) {
  QApplication app(argc, argv);
  app.setQuitOnLastWindowClosed(false);
  app.setApplicationName("DOCapture");
  app.setDesktopFileName("docapture");
#ifndef Q_OS_WIN
  if(app.arguments().contains("--install-desktop")){
    const auto root=QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    auto exe=QCoreApplication::applicationFilePath();
    if(root.isEmpty() || exe.contains(QRegularExpression(R"rx([\r\n"\\$`])rx")))return 2;
    exe.replace("%","%%");
    QFile entry(":/docapture.desktop"),icon(":/docapture.svg");
    if(!entry.open(QIODevice::ReadOnly)||!icon.open(QIODevice::ReadOnly))return 1;
    auto content=entry.readAll();
    content.replace("Exec=DOCapture","Exec=\""+exe.toUtf8()+"\"");
    auto save=[&](QString tail,const QByteArray &bytes){
      const auto path=root+tail;
      if(!QDir().mkpath(QFileInfo(path).absolutePath()))return false;
      QSaveFile file(path);
      return file.open(QIODevice::WriteOnly) && file.write(bytes)==bytes.size() && file.commit();
    };
    return save("/icons/hicolor/scalable/apps/docapture.svg",icon.readAll()) &&
           save("/applications/docapture.desktop",content)?0:1;
  }
#endif
#ifndef Q_OS_WIN
  const auto old = QDir::cleanPath(folder() + "/../DOCA-Capture/capture.ini");
  const auto current = folder() + "/capture.ini";
  if (!app.arguments().contains("--self-test") && !app.arguments().contains("--check-interface") && QFile::exists(old) &&
      !QFile::exists(current)) {
    QDir().mkpath(folder());
    QFile::copy(old, current);
  }
#endif
  const auto args = app.arguments();
  if(args.contains("--self-test") || args.contains("--check-interface") ||
     args.contains("--check-studio") || args.contains("--check-encoder"))prepareEditor();
  if(args.contains("--check-interface")){
    app.setFont(QFont(QFontDatabase::systemFont(QFontDatabase::FixedFont)));
    Editor w(true);
    return w.checkInterface()?0:1;
  }
  if (args.contains("--check-studio")) {
    int result=Studio::checkInterface();
    if(result) return result;
    Editor editor(true);
    editor.show();
    app.processEvents();
    editor.showStudio();
    app.processEvents();
    auto active=app.activeWindow();
    if(editor.isVisible()) return 10;
    auto windows=app.topLevelWidgets();
    for(auto window:windows)
      if(window->isVisible() && window->objectName()=="studio") active=window;
    if(!active || active->objectName()!="studio" || !active->isMaximized()) return 11;
    for(auto button:active->findChildren<QPushButton*>("space"))
      if(!button->isChecked()) button->click();
    app.processEvents();
    return editor.isVisible()?0:12;
  }
  if (args.contains("--check-encoder")) {
    QTemporaryDir tmp;
    if (!tmp.isValid())
      return 1;
    return Studio::check(tmp.filePath("test.mp4"));
  }
  if (args.contains("--check-screen")) {
    Capture cap(nullptr);
    int code = 1;
    QObject::connect(&cap, &Capture::ready, &app,
                     [&](QImage im, QString) { code = im.isNull() ? 1 : 0; });
    cap.grab(app.primaryScreen(), true);
    return code;
  }
  if(args.contains("--check-formats")) return Formats::check()?0:1;
  if (args.contains("--self-test")) {
    Editor w(true);
    w.show();
    app.processEvents();
    return w.grab().isNull() ? 1 : 0;
  }
  auto id = "doca-" + QString::fromLatin1(
                          QCryptographicHash::hash(folder().toUtf8(),
                                                   QCryptographicHash::Sha256)
                              .toHex()
                              .left(16));
  QLocalServer server;
  server.setSocketOptions(QLocalServer::UserAccessOption);
  QLockFile lock(QDir::temp().filePath(id + ".lock"));
  if (!lock.tryLock(100)) {
    QLocalSocket socket;
    socket.connectToServer(id);
    if (socket.waitForConnected(1200)) {
      socket.write(launchCommand(args,true) + "\n");
      socket.waitForBytesWritten(1000);
      return 0;
    }
    if (lock.error() == QLockFile::LockFailedError)
      return 2;
  } else {
    QLocalServer::removeServer(id);
    server.listen(id);
  }
  Resident resident;
  auto invoke=[&](QByteArray c){resident.invoke(c);};
  QObject::connect(&server, &QLocalServer::newConnection, &app, [&] {
    while (auto s = server.nextPendingConnection()) {
      s->setReadBufferSize(64);
      QObject::connect(s, &QLocalSocket::disconnected, s,
                       &QObject::deleteLater);
      auto read = [&, s] {
        if (s->canReadLine()) {
          auto c = s->readLine().trimmed();
          s->disconnectFromServer();
          invoke(c);
        }
      };
      QObject::connect(s, &QLocalSocket::readyRead, s, read);
      read();
    }
  });
  invoke(launchCommand(args,false));
  return app.exec();
}
