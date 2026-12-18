#include "formats.h"
#include "dialogs.h"
#include "actionbar.h"
#include "canvas.h"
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
    p.setPen(QPen(QColor(state == QIcon::Off ? "#bfdbfe" : "#0b1c34"), 1.8,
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
  Canvas *canvas = new Canvas;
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
  bool dirty = false, busy = false;
  QStringList names = {"Mover",      "Recortar", "Flecha",    "Rectángulo",
                       "Elipse",     "Paso",     "Texto",     "Lápiz",
                       "Cubrir",     "Resaltar", "Bocadillo", "Pixelar",
                       "Desenfocar", "Foco",     "Lupa",      "Imagen"};
  QComboBox *styles = new QComboBox;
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
  const QString defaultKeys="VCFRENTPOHBDXAL";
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
    auto key=QString("library/%1").arg(t);
    auto entries=QJsonDocument::fromJson(cfg.value(key).toByteArray()).object();
    if(cfg.contains(QString("favorite/%1/color").arg(t)))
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
    menu.addAction("Copiar imagen",this,[this]{qApp->clipboard()->setImage(canvas->renderImage());});
    menu.addAction("Exportar…",this,[this]{save(false);});
    menu.exec(global);
  }
  void oldFavorite(){
    int t=activeType();
    auto k=QString("favorite/%1/").arg(t);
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
      help = "Comprueba la imagen exportada antes de compartir.";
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
    if (styles->count())
      styles->setCurrentIndex(i >= 0 ? canvas->doc().marks.at(i).variant
                                     : canvas->defaults[t]);
    bool many=canvas->multiple();
    if(mark && Mark::rotates(t) && edit && help.isEmpty()) help="Arrastra el tirador circular para girar. Mayús ajusta el giro a 15°.";
    if(mark && mark->hasPoint())help=t==Arrow?"Arrastra los controles amarillos para curvar la flecha.":"Arrastra el punto amarillo para mover la punta. Doble clic para editar.";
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
    int widest=0;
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
      auto *k = new QShortcut(QKeySequence(keys), this);
      connect(k, &QShortcut::activated, this, fn);
      b->setToolTip(title + " · " + keys);
    }
    return b;
  }
  void info(QString s) { statusBar()->showMessage(s, 8000); }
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
    if (canvas->doc().image.isNull())return false;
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
    QSaveFile f(path);
    bool ok = f.open(QIODevice::WriteOnly);
    if (ok) {
      auto data = canvas->project();
      ok = !data.isEmpty() && f.write(data) == data.size();
    }
    if (!ok || !f.commit()) {
      QMessageBox::warning(this, "Guardar", "No se pudo escribir el archivo.");
      return false;
    }
    dirty = false;
    sync();
    info("Guardado en " + path);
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
  void open() {
    auto path = QFileDialog::getOpenFileName(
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
      if (!f.open(QIODevice::ReadOnly) || f.size() > 256 * 1024 * 1024 ||
          !canvas->restore(f.readAll())) {
        info("Proyecto no válido o mayor de 256 MiB");
        return;
      }
    } else {
      QString error;
      auto im = Formats::read(path,error);
      if (im.isNull()) {
        QMessageBox::warning(this,"Abrir",error);
        return;
      }
      canvas->load({im, {}});
    }
    dirty = false;
    sync();
  }
  void sync() {
    auto &doc = canvas->doc();
    setWindowTitle(QString(dirty ? "* " : "") + "DOCapture 0.18.0");
    undoBtn->setEnabled(canvas->canUndo());
    redoBtn->setEnabled(canvas->canRedo());
    for (int i = 0; i < tools.size(); i++)
      tools[i]->setChecked(canvas->tool == i);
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
      if (m.type == Step)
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
          QString("%1 × %2 px    ·    %3 objetos    ·    %4")
              .arg(doc.image.width())
              .arg(doc.image.height())
              .arg(doc.marks.size())
              .arg(names[canvas->tool]));
  }
  void monitors() {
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
  Editor(bool testing = false) {
    resize(1120, 730);
    setMinimumSize(780, 520);
    QPixmap logo(64, 64);
    logo.fill(Qt::transparent);
    {
      QPainter p(&logo);
      p.setRenderHint(QPainter::Antialiasing);
      p.setBrush(QColor("#60a5fa"));
      p.setPen(Qt::NoPen);
      p.drawRoundedRect(1, 1, 62, 62, 14, 14);
      p.setPen(QPen(QColor("#0b1c34"), 7));
      p.drawEllipse(15, 15, 34, 34);
    }
    setWindowIcon(QIcon(logo));
    auto root = new QWidget;
    setCentralWidget(root);
    auto v = new QVBoxLayout(root);
    auto top = new ActionBar;
    v->addLayout(top);
    auto file=menuBar()->addMenu("&Archivo");
    auto edit=menuBar()->addMenu("&Edición");
    auto image=menuBar()->addMenu("&Imagen");
    auto layer=menuBar()->addMenu("Ca&pas");
    auto textMenu=menuBar()->addMenu("&Texto y OCR");
    auto view=menuBar()->addMenu("&Ver");
    auto options=new QDialog(this);
    options->setWindowTitle("Opciones de captura");
    options->setMinimumWidth(330);
    top->addWidget(Workspace::navigation(false,[this]{showStudio();}));
    auto studioKey=new QShortcut(QKeySequence("Ctrl+Shift+R"),this);
    connect(studioKey,&QShortcut::activated,this,[this]{showStudio();});
    auto capture=button(top,"Capturar",[this]{ take(region->isChecked()); },"Ctrl+N");
    capture->setObjectName("primary");
    auto arrow=button(top,"Opciones de captura",[options]{options->exec();});
    arrow->setText({});
    arrow->setToolTip("Opciones de captura");
    arrow->setIcon(QIcon(":/ui/down.xpm"));
    auto flat=[](QPushButton *b){b->setObjectName("flat");return b;};
    flat(arrow);
    flat(button(top,"Abrir",[this]{open();},"Ctrl+O"));
    file->addAction("Abrir PDF…",QKeySequence("Ctrl+Shift+O"),this,[this]{openPdf();});
    file->addAction("Opciones de captura…",options,&QDialog::exec);
    file->addAction("Preferencias…",this,[this]{settingsDialog();});
    edit->addAction("Pegar imagen",QKeySequence("Ctrl+V"),this,[this]{
      auto im=qApp->clipboard()->image();
      if(!im.isNull() && confirm()) canvas->load({im,{}});
    });
    undoBtn=flat(button(top,"Deshacer",[this]{canvas->undo();},"Ctrl+Z"));
    redoBtn=flat(button(top,"Rehacer",[this]{canvas->undo(true);},"Ctrl+Shift+Z"));
    undoBtn->setText({});redoBtn->setText({});
    undoBtn->setIcon(toolIcon(20));redoBtn->setIcon(toolIcon(21));
    top->addStretch();

    flat(button(top,"Copiar",[this]{
      if(!canvas->doc().image.isNull()){
        qApp->clipboard()->setImage(canvas->renderImage());info("Imagen copiada");
      }
    },"Ctrl+C"));
    file->addAction("Guardar proyecto…",QKeySequence("Ctrl+S"),this,[this]{save(true);});
    button(top,"Exportar…",[this]{save(false);},"Ctrl+Shift+S");
    image->addAction("Añadir imágenes…",QKeySequence("Ctrl+I"),this,[this]{combine();});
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
    auto body = new QHBoxLayout;
    v->addLayout(body, 1);
    auto left = new QVBoxLayout;
    auto rail = new QWidget;
    rail->setLayout(left);
    left->setContentsMargins(0, 0, 3, 0);
    left->setSpacing(1);
    toolArea->setWidget(rail);
    toolArea->setWidgetResizable(true);
    toolArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    body->addWidget(toolArea);
    canvas->widthPx = qBound(1, cfg.value("width", 6).toInt(), 36);
    for (int t : {Arrow, Step, Box, Lens, Picture,Text,Bubble,Focus,Mosaic,Blur})
      canvas->defaults[t] =
          qBound(0, cfg.value(QString("style/%1").arg(t), 0).toInt(),
                 (t==Step || t==Text) ? 2 : t==Bubble ? 4 : t==Arrow ? 7 : (t==Focus || t==Mosaic || t==Blur)?1:3);
    for (int i = 0; i < Picture; i++) {
      if(i==Arrow || i==Cover || i==Mosaic){
        auto rule=new QFrame;
        rule->setFixedHeight(1);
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
    left->addStretch();
    removeButton=button(left, "Eliminar", [this] { canvas->erase(); }, "Delete");
    applyAppearance();
    auto scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setWidget(canvas);
    body->addWidget(scroll, 1);
    auto right = new QWidget;
    auto inspector = new QVBoxLayout(right);
    inspector->setContentsMargins(2,0,3,2);
    inspector->setSpacing(6);
    auto rightScroll = new QScrollArea;
    rightScroll->setObjectName("inspector");
    rightScroll->setWidgetResizable(true);
    rightScroll->setWidget(right);
    body->addWidget(rightScroll);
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
        stop->setVisible(active);
        if(!active) lastRect={};
        info(message);
      });
      auto hint=new QLabel;
      hint->setWordWrap(true);
      hint->setStyleSheet("color:#b4c6df");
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
    propertyHint->setWordWrap(true);
    box->addWidget(propertyHint);
    propertyHint->setStyleSheet("color:#b4c6df");
    connect(styles, &QComboBox::activated, this, [this](int value) {
      int i = canvas->selected,
          t = i >= 0 ? canvas->doc().marks.at(i).type : canvas->tool;
      cfg.setValue(QString("style/%1").arg(t), value);
      canvas->variant(t, value);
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
      TextTools::recognize(this,cfg,canvas->renderImage(),true);
    });
    textMenu->addAction("Reconocer imagen…",this,[this]{TextTools::recognize(this,cfg,canvas->renderImage());});
    textMenu->addAction("Copiar texto",QKeySequence("Ctrl+Shift+Y"),this,[this]{
      if(TextTools::quickCopy(this,cfg,canvas->renderImage())) info("Texto copiado");
    });
    textMenu->addAction("Leer portapapeles",QKeySequence("Ctrl+Shift+V"),this,[this]{TextTools::clipboard(this,cfg);});
    textMenu->addSeparator();
    textMenu->addAction("Extraer texto de PDF…",this,[this]{TextTools::pdf(this,cfg);});
    textMenu->addAction("Exportar PDF buscable…",this,[this]{
      auto im=canvas->renderImage();
      if(!im.isNull())TextTools::searchable(this,cfg,{},1,[&](int){return im;});
      else info("Abre una imagen para exportarla");
    });
    textMenu->addAction("Motores…",this,[this]{TextTools::engines(this,cfg);});
    right->ensurePolished();
    rightScroll->setFixedWidth(std::max({264, right->minimumSizeHint().width()+26,
      fontMetrics().horizontalAdvance("Redondeado y sombra")+98,
      fontMetrics().horizontalAdvance("TrazoRelleno   100 %")+96}));
    view->addAction("Fijar imagen",QKeySequence("Ctrl+Shift+F"),this,[this]{
      auto im=canvas->renderImage();
      if(!im.isNull()) (new PinWindow(im))->show();
    });
    view->addAction("Mostrar u ocultar paneles",QKeySequence("F6"),this,[this,rightScroll]{
      bool show=rightScroll->isHidden();
      rightScroll->setVisible(show);
      toolArea->setVisible(show);
    });
    auto zoom=new QWidget;
    auto zoomBar=new QHBoxLayout(zoom);
    zoomBar->setContentsMargins(0,0,0,0);
    zoomBar->setSpacing(0);
    flat(button(zoomBar,"−",[this]{canvas->adjust(.8);},"Ctrl+-"));
    flat(button(zoomBar,"Ajustar",[this]{canvas->adjust(0);},"Ctrl+0"));
    flat(button(zoomBar,"+",[this]{canvas->adjust(1.25);},"Ctrl++"));
    statusBar()->addPermanentWidget(zoom);
    connect(canvas, &Canvas::changed, this, [this] {
      dirty = true;
      sync();
    });
    connect(canvas, &Canvas::picked, this, [this] { sync(); });
    connect(new QShortcut(Qt::Key_Escape, this), &QShortcut::activated, this,
            [this] { canvas->use(Move); });
    connect(&cap, &Capture::triggered, this,
            [this] { take(region->isChecked()); });
    connect(&cap, &Capture::ready, this, [this](QImage img, QString msg) {
      if (img.isNull()) {
        pending = 0;
        busy = false;
        reveal();
        info(msg);
        return;
      }
      img.setDevicePixelRatio(1);
      if (pending) {
        int action = std::exchange(pending, 0);
        if (img.size() != lastSize) {
          busy = false;
          reveal();
          info("Cambió la resolución. Vuelve a seleccionar la región.");
          return;
        }
        deliver(action, img.copy(lastRect), msg);
        return;
      }
      if (!afterCrop) {
        deliver(Region::Edit, img, msg);
        return;
      }
      Region picker(img, img.size() == lastSize ? lastRect : QRect(),
                    quickRegion);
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
      int action = picker.pick(mode()==Capture::Desktop || mode()==Capture::Standard);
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
      if (!Capture::portal() && refresh->isChecked()) {
        pending = action;
        QTimer::singleShot(250, this,
                           [this] { cap.grab(target, cursor->isChecked(),mode()); });
        return;
      }
      deliver(action, picker.resultImage(), msg);
    });
    sync();
    if (testing)
      return;
    if (!Capture::portal()) {
      auto activate = [this, keys](bool on) {
        if (!cap.hotkey(on, keys->currentIndex())) {
          shortcut->setChecked(false);
          info("Atajo ocupado. Puedes invocar --region desde el sistema.");
        }
      };
      connect(shortcut, &QCheckBox::toggled, this, activate);
      connect(keys, &QComboBox::currentIndexChanged, this,
              [this, activate](int index) {
                cap.hotkey(false);
                cfg.setValue("keyIndex", index);
                activate(shortcut->isChecked());
              });
      activate(shortcut->isChecked());
    }
    if (QSystemTrayIcon::isSystemTrayAvailable()) {
      tray = new QSystemTrayIcon(windowIcon(), this);
      auto menu = new QMenu(this);
      menu->addAction("Copiar texto de una región", this,
                      [this] { take(true, true); });
      menu->addAction("Capturar región", this, [this] { take(true); });
      menu->addAction("Capturar escritorio",this,[this]{take(false,false,true);});
      menu->addSeparator();
      menu->addAction("Abrir Studio",this,[this]{showStudio();});
      menu->addAction("Iniciar grabación…",this,[this]{showStudio(true);});
      menu->addSeparator();
      auto endSession=menu->addAction("Detener sesión rápida",&cap,&Capture::stopRapid);
      endSession->setVisible(false);
      connect(&cap,&Capture::rapidChanged,endSession,[endSession](bool on,QString){endSession->setVisible(on);});
      menu->addAction("Mostrar editor", this, [this] { reveal(); });
      menu->addAction("Salir", this, [this] {
        if(studio && studio->property("canReturn").toBool()) studio->close();
        close();
      });
      tray->setContextMenu(menu);
      tray->setToolTip("DOCapture");
      connect(tray, &QSystemTrayIcon::activated, this, [this](auto reason) {
        if (reason == QSystemTrayIcon::Trigger){
          if(studio) showStudio();else reveal();
        }
      });
      tray->show();
      view->addAction("Minimizar a la bandeja",this,[this]{hide();});
    }
  }
  bool checkInterface() {
    QFile report("interface-results.txt");
    report.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text);
    QTextStream log(&report);
    log<<"Font "<<font().family()<<" / "<<fontMetrics().height()<<Qt::endl;
    for(const auto path:{":/ui/up.xpm",":/ui/down.xpm",":/ui/check.xpm"})
      if(QPixmap(path).isNull()){log<<"Missing "<<path<<Qt::endl;return false;}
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
      log<<"Window "<<width()<<" x "<<height()<<" overflow "
         <<inspector->horizontalScrollBar()->maximum()<<" / "<<toolArea->horizontalScrollBar()->maximum()
         <<" panels "<<inspector->width()<<" / "<<toolArea->width()<<Qt::endl;
      for(auto b:findChildren<QPushButton*>()) {
        if(b->isVisible() && b->parentWidget()==centralWidget() && !centralWidget()->rect().contains(b->geometry())) {log<<"Outside bar "<<b->text()<<Qt::endl;return false;}
        if(b->isVisible() && b->width()<b->sizeHint().width()){
          log<<"Clipped ["<<b->text()<<"] "<<b->width()<<" need "<<b->sizeHint().width()<<Qt::endl;
          return false;
        }
      }
      if(inspector->horizontalScrollBar()->maximum() || toolArea->horizontalScrollBar()->maximum())
        return false;
    }
    for(int t=0;t<Picture;++t){
      canvas->use(t);qApp->processEvents();
      if(inspector->horizontalScrollBar()->maximum()) return false;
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
  QCheckBox *refresh = nullptr;
  int pending = 0;
  QPointer<QScreen> target;
  QRect lastRect;
  QSize lastSize;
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
    if (confirm()) {
      canvas->load({img, {}});
      if (!msg.isEmpty())
        info(msg);
    }
  }
  bool afterCrop = false, quickRegion = false;
  void showStudio(bool quick=false){
    if(busy || qApp->activeModalWidget()) return;
    if(!studio){
      cap.stopRapid();
      studio=Studio::create();
      studio->setWindowIcon(windowIcon());
      studio->setAttribute(Qt::WA_DeleteOnClose);
      connect(studio,&QDialog::finished,this,[this]{
        studio=nullptr;
        reveal();
      });
      studio->setScreen(screen());
      auto available=screen()->availableGeometry();
      auto pos=(isVisible()?geometry():available).center()-studio->rect().center();
      pos.setX(qMax(available.left(),qMin(pos.x(),available.right()-studio->width()+1)));
      pos.setY(qMax(available.top(),qMin(pos.y(),available.bottom()-studio->height()+1)));
      studio->move(pos);
      hide();
    }
    if(studio->isMinimized()) studio->showNormal();
    else studio->show();
    studio->raise();
    studio->activateWindow();
    if(quick) QTimer::singleShot(0,studio,[this]{if(studio) Studio::quickRecord(studio);});
  }
  void reveal() {
    if(studio){
      if(studio->property("canReturn").toBool()) studio->close();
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
  void take(bool crop, bool quick = false, bool desktop=false) {
    if(studio){
      if(!studio->property("canReturn").toBool()){showStudio();return;}
      studio->close();
      if(studio) return;
    }
    if (busy || QApplication::activeModalWidget())
      return;

    busy = true;
    afterCrop = crop;
    quickRegion = quick;
    hide();
    QTimer::singleShot(300 + 1000 * delay->value(), this, [this,desktop] {
      int i = screens->currentIndex() - (Capture::portal()?0:2);
      auto s =
          i < 0 ? qApp->screenAt(QCursor::pos()) : qApp->screens().value(i);
      target = s ? s : qApp->primaryScreen();
      cap.grab(target, cursor->isChecked(),desktop?Capture::Desktop:mode());
    });
  }
  void closeEvent(QCloseEvent *e) override {
    if(studio){e->ignore();showStudio();return;}
    if (confirm()) {
      cap.stopRapid();
      e->accept();
      qApp->quit();
    } else
      e->ignore();
  }
};
int main(int argc, char **argv) {
  QApplication app(argc, argv);
  app.setQuitOnLastWindowClosed(false);
  app.setApplicationName("DOCapture");
  app.setDesktopFileName("docapture");
#ifndef Q_OS_WIN
  const auto old = QDir::cleanPath(folder() + "/../DOCA-Capture/capture.ini");
  const auto current = folder() + "/capture.ini";
  if (!app.arguments().contains("--self-test") && !app.arguments().contains("--check-interface") && QFile::exists(old) &&
      !QFile::exists(current)) {
    QDir().mkpath(folder());
    QFile::copy(old, current);
  }
#endif
  app.setStyle("Fusion");
  QFont ui;
  ui.setFamilies({"Inter","Noto Sans","Segoe UI","DejaVu Sans"});
  app.setFont(ui);
  auto palette=app.palette();
  palette.setColor(QPalette::Highlight,QColor("#2563eb"));
  palette.setColor(QPalette::HighlightedText,Qt::white);
  palette.setColor(QPalette::Accent,QColor("#60a5fa"));
  palette.setColor(QPalette::Link,QColor("#60a5fa"));
  app.setPalette(palette);
  app.setStyleSheet(R"CSS(
    QWidget {background:#191f29;color:#e8eef8;font-size:14px}
    QToolTip {color:#f5f9ff;background:#263852;border:1px solid #6084ac;padding:5px}
    QPushButton,QComboBox,QAbstractSpinBox {
      background:#2a3444;border:1px solid #404d60;border-radius:6px;
      padding:6px 8px;min-height:18px
    }
    QPushButton:hover,QComboBox:hover,QAbstractSpinBox:hover {background:#35445a;border-color:#637996}
    QPushButton:pressed {background:#1e3a5f}
    QPushButton:checked,QPushButton#primary {background:#60a5fa;color:#081c35;border-color:#74b2fd}
    QPushButton:checked:hover,QPushButton#primary:hover {background:#8ac2ff}
    QPushButton#primary:pressed {background:#4692eb}
    QPushButton:disabled,QPushButton#primary:disabled,QComboBox:disabled,QAbstractSpinBox:disabled {
      color:#97a6bb;background:#222b37;border-color:#344051
    }
    QPushButton#section,QPushButton#section:checked {
      text-align:left;padding:3px 5px;background:#202c3c;color:#b9d8ff;
      border:1px solid #2e4058;border-radius:5px;font-weight:bold
    }
    QPushButton#section:hover {background:#2b3e57}
    QCheckBox {spacing:7px;min-height:20px}
    QCheckBox::indicator {width:15px;height:15px;border:1px solid #8597b0;border-radius:4px;background:#111923}
    QCheckBox::indicator:hover {border-color:#9aceff}
    QCheckBox::indicator:checked {background:#60a5fa;border-color:#60a5fa;image:url(:/ui/check.xpm)}
    QCheckBox::indicator:disabled {background:#2c3542;border-color:#4b586b}
    QCheckBox::indicator:checked:disabled {background:#71829a}
    QCheckBox:disabled {color:#94a3b8}
    QListWidget,QPlainTextEdit,QLineEdit,QComboBox QAbstractItemView {
      background:#101722;border:1px solid #36465c;border-radius:4px;padding:4px;
      selection-background-color:#2563eb;selection-color:white
    }
    QAbstractSpinBox,QComboBox {padding-right:30px}
    QAbstractSpinBox QLineEdit,QComboBox QLineEdit {border:0;background:transparent;padding:0}
    QAbstractSpinBox::up-button,QAbstractSpinBox::down-button,QComboBox::drop-down {
      subcontrol-origin:border;width:26px;background:#374960;border-left:1px solid #4d627d
    }
    QAbstractSpinBox::up-button {subcontrol-position:top right;border-top-right-radius:6px;border-bottom:1px solid #202c3c}
    QAbstractSpinBox::down-button {subcontrol-position:bottom right;border-bottom-right-radius:6px}
    QComboBox::drop-down {subcontrol-position:top right;border-top-right-radius:6px;border-bottom-right-radius:6px}
    QAbstractSpinBox::up-button:hover,QAbstractSpinBox::down-button:hover,QComboBox::drop-down:hover {background:#2563eb}
    QAbstractSpinBox::up-button:pressed,QAbstractSpinBox::down-button:pressed {background:#1e3a5f}
    QAbstractSpinBox::up-arrow {image:url(:/ui/up.xpm);width:12px;height:8px}
    QAbstractSpinBox::down-arrow,QComboBox::down-arrow {image:url(:/ui/down.xpm);width:12px;height:8px}
    QListWidget::item {padding:5px}
    QListWidget::item:selected {background:#1e3a5f;color:#dbeafe;border-left:3px solid #60a5fa}
    QPushButton#section:focus,QPushButton:focus,QComboBox:focus,QAbstractSpinBox:focus,QLineEdit:focus,QPlainTextEdit:focus {border:1px solid #60a5fa}
    QSlider::sub-page:horizontal,QProgressBar::chunk {background:#60a5fa}
    QTextEdit {selection-background-color:#2563eb;selection-color:white}
    QScrollArea {border:0}
    QScrollBar:vertical {background:#131b27;width:13px;margin:0}
    QScrollBar::handle:vertical {background:#536986;min-height:28px;border-radius:4px;margin:2px}
    QScrollBar::handle:vertical:hover {background:#80baff}
    QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical {height:0}
    QScrollBar::add-page:vertical,QScrollBar::sub-page:vertical {background:transparent}
    QMenuBar {padding:2px 6px;background:#151b24;border-bottom:1px solid #29313e}
    QMenuBar::item {padding:5px 9px;background:transparent}
    QMenuBar::item:selected,QMenu::item:selected {background:#27476b}
    QMenu {padding:5px;border:1px solid #3c4656}
    QMenu::item {padding:7px 24px}
    QMenu::separator {height:1px;background:#374353;margin:5px}
    QPushButton#flat,QPushButton#tool {background:transparent;border:1px solid transparent;color:#d2dbe9}
    QPushButton#flat:hover,QPushButton#tool:hover {background:#2b384b}
    QPushButton#tool:checked {background:#65acff;color:#081c35}
    QPushButton#flat:focus,QPushButton#tool:focus {border:1px solid #579be6}
    QTabWidget::pane {border:0;border-top:1px solid #354050}
    QTabBar::tab {padding:9px 12px;color:#a8b7cc;border-bottom:2px solid transparent}
    QTabBar::tab:selected {color:#81baff;border-bottom:2px solid #60a5fa}
    QStatusBar {color:#a7b3c5;border-top:1px solid #303947}
    QStatusBar::item {border:0}
    QPushButton#space,QPushButton#source {background:transparent;color:#bfd0e4;border:1px solid transparent;padding:7px 10px}
    QPushButton#source {text-align:left;padding:9px}
    QPushButton#space:hover,QPushButton#source:hover {background:#263548}
    QPushButton#space:checked,QPushButton#source:checked {background:#203c5a;color:#a8d1ff;border-color:#365878}
    QPushButton#space:focus,QPushButton#source:focus {border:1px solid #60a5fa}
    QLabel#heading {font-weight:bold;font-size:17px;padding-bottom:5px}
    QLabel#hint {color:#a7b9d1}
    QLabel#clock {font-weight:bold;font-size:16px;padding:3px 6px}
    QWidget#mixPanel {border-top:1px solid #374253}
    QStackedWidget#properties {border-left:1px solid #374253}
    QProgressBar {background:#0d141e;border:1px solid #344256;border-radius:4px;text-align:center}
    QProgressBar::chunk {background:#3988e3;border-radius:3px}
    QPushButton#record:enabled {background:#be3348;color:white;border:1px solid #fd6a7c}
    QPushButton#stop:enabled {color:#ffabb6;border-color:#9c4a59;background:#462831}
    QSlider::groove:horizontal {background:#35445a;height:5px;border-radius:2px}
    QSlider::handle:horizontal {background:#b3d5ff;width:13px;border-radius:6px;margin:-4px 0}
    QLabel#subhead {font-size:15px;font-weight:bold;color:#91c4ff;padding:3px 0}
    QScrollBar:horizontal {background:#131b27;height:13px;margin:0}
    QScrollBar::handle:horizontal {background:#536986;min-width:28px;border-radius:4px;margin:2px}
    QScrollBar::handle:horizontal:hover {background:#80baff}
    QScrollBar::add-line:horizontal,QScrollBar::sub-line:horizontal {width:0}
    QScrollBar::add-page:horizontal,QScrollBar::sub-page:horizontal {background:transparent}
    QSplitter::handle {background:#303c4f}
    QSplitter::handle:hover {background:#60a5fa}
    QComboBox QAbstractItemView {selection-background-color:#254971;selection-color:white}
    QMessageBox QLabel {padding:4px}
    QLineEdit:focus,QPlainTextEdit:focus,QAbstractSpinBox:focus,QComboBox:focus {border-color:#60a5fa}
  )CSS");
  auto args = app.arguments();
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
    if(!active || active->objectName()!="studio") return 11;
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
  QByteArray cmd = args.contains("--studio") ? "studio"
                   : args.contains("--record") ? "record"
                   : args.contains("--ocr")       ? "ocr"
                   : args.contains("--region")  ? "region"
                   : args.contains("--capture") ? "capture"
                                                : "show";
  QLocalServer server;
  server.setSocketOptions(QLocalServer::UserAccessOption);
  QLockFile lock(QDir::temp().filePath(id + ".lock"));
  if (!lock.tryLock(100)) {
    QLocalSocket socket;
    socket.connectToServer(id);
    if (socket.waitForConnected(1200)) {
      socket.write(cmd + "\n");
      socket.waitForBytesWritten(1000);
      return 0;
    }
    if (lock.error() == QLockFile::LockFailedError)
      return 2;
  } else {
    QLocalServer::removeServer(id);
    server.listen(id);
  }
  Editor editor;
  auto invoke = [&](QByteArray c) {
    if (c == "show")
      editor.reveal();
    else if (c == "studio" || c == "record")
      editor.showStudio(c == "record");
    else if (c == "ocr")
      editor.take(true, true);
    else if (c == "capture" || c == "region")
      editor.take(c == "region");
  };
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
  invoke(cmd);
  return app.exec();
}
