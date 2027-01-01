#include "editor.h"
#include "dialogs.h"
#include "theme.h"
#include "commands.h"
#include "teaching.h"
#include "workspace.h"
#include "texttools.h"
#include <algorithm>
#include <utility>

QIcon Editor::toolIcon(int tool) {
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

QIcon Editor::sample(QColor c){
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

QColor Editor::currentFill() const {
  return canvas->selected<0?canvas->fills[canvas->tool]:canvas->doc().marks.at(canvas->selected).fill;
}

QString Editor::keyFor(int i) const {
  return cfg.value(QString("keys/%1").arg(i),defaultKeys.mid(i,1)).toString();
}

int Editor::activeType() const {
  int i=canvas->selected;
  return i<0?canvas->tool:canvas->doc().marks.at(i).type;
}

Mark Editor::currentStyle() const {
  int t=activeType();
  if(canvas->selected>=0)return canvas->doc().marks.at(canvas->selected);
  Mark m{t,{},{},canvas->ink,canvas->widthPx};
  m.fill=currentFill();m.outline=!canvas->noStroke[t];
  m.variant=canvas->defaults[t];m.fontPixels=canvas->bubblePixels;
  m.shadow=canvas->shadows[t];m.rich=canvas->textStyle[t];
  return m;
}

void Editor::stylesMenu(QMenu *menu){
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

void Editor::shadowDialog(){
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

void Editor::contextAt(QPoint global){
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

void Editor::oldFavorite(){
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

void Editor::refreshStyle() {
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
    help = "Comparte una copia aplanada o la imagen exportada. El proyecto editable conserva el original.";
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

void Editor::changeTheme(int mode){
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

void Editor::setupAppearance(QMenu *view,ActionBar *top){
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

void Editor::choose(Family &f,int i){
  f.current=i;
  f.button->setText(names[i]);f.button->setIcon(toolIcon(i));
  f.button->setAccessibleName(f.name+" · "+names[i]);
  f.button->setToolTip(tools[i]->toolTip()+"  ·  "+f.name);
  if(!testingUI && cfg.value("family/"+f.name,-1).toInt()!=i)cfg.setValue("family/"+f.name,i);
}

void Editor::installFamilies(QVBoxLayout *bar){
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

void Editor::paletteDialog(){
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

void Editor::applyAppearance() {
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

void Editor::settingsDialog() {
  QDialog d(this);
  auto root=Dialogs::root(d,"Preferencias",700,540);
  auto pages=new QTabWidget;
  pages->setObjectName("preferencesPages");
  pages->setAccessibleName("Categorías de preferencias");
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
  auto search=new QLineEdit;
  search->setObjectName("filterTools");
  search->setAccessibleName("Buscar herramienta");
  search->setPlaceholderText("Buscar herramienta…");
  search->setClearButtonEnabled(true);
  hotkeys->addWidget(search);
  auto empty=Dialogs::label("No hay herramientas con ese nombre.");
  hotkeys->addWidget(empty);
  auto keyForm=Dialogs::form(hotkeys);
  QList<QComboBox*> combos;
  for(int i=0;i<Picture;i++){
    auto cb=new QComboBox;
    cb->setObjectName("toolLetter");
    cb->setAccessibleName(names[i]);
    cb->addItem("Sin atajo",QString());
    for(char ch='A';ch<='Z';++ch){
      QString letter=QString(QChar::fromLatin1(ch));
      cb->addItem(letter,letter);
    }
    cb->setCurrentIndex(qMax(0,cb->findData(keyFor(i))));
    keyForm->addRow(names[i],cb);
    combos<<cb;
  }
  auto filter=[=,this]{
    int count=0;
    auto query=Commands::fold(search->text().trimmed());
    for(int i=0;i<combos.size();++i){
      bool match=Commands::fold(names[i]).contains(query);
      keyForm->setRowVisible(i,match);
      if(match)++count;
    }
    empty->setVisible(!count);
  };
  connect(search,&QLineEdit::textChanged,&d,filter);
  filter();
  button(hotkeys,"Restablecer atajos",[this,combos,search]{
    search->clear();
    for(int i=0;i<combos.size();++i) combos[i]->setCurrentIndex(combos[i]->findData(defaultKeys.mid(i,1)));
  })->setAutoDefault(false);
  editor->addWidget(Dialogs::label("Barra de herramientas","subhead"));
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
  capture->addWidget(Dialogs::label("Selección de región","subhead"));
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
  text->addWidget(Dialogs::label("Selección en Lens","subhead"));
  auto lens=check(text,"Iniciar Lens en modo Rectángulo",cfg.value("lens/rectangle",true).toBool());
  auto join=check(text,"Unir líneas de cada zona",cfg.value("lens/join",false).toBool());
  auto enlarge=check(text,"Ampliar la imagen antes del OCR",cfg.value("text/large",false).toBool());
  text->addWidget(Dialogs::label("Lens recuerda el último modo utilizado. Selecciona varias etiquetas con Ctrl y arrastrar."));
  text->addWidget(Dialogs::label("Reconocimiento local","subhead"));
  auto engines=button(text,"Configurar motores e idiomas…",[this,&d]{TextTools::engines(&d,cfg);});
  engines->setAutoDefault(false);
  text->addWidget(Dialogs::label("Los cambios de motores se guardan en su propia ventana."));
  text->addStretch();
  auto conflict=Dialogs::label("");
  conflict->setObjectName("keyConflict");
  root->addWidget(conflict);
  auto buttons=Dialogs::footer(d,root,"Guardar",false);
  auto validate=[=,this]{
    QMap<QString,int> used;
    QString msg;
    for(int i=0;i<combos.size();++i){
      auto key=combos[i]->currentData().toString();
      if(key.isEmpty())continue;
      if(used.contains(key)){
        msg=QString("Atajos · %1 está asignada a %2 y %3. Cambia una de las dos teclas.").arg(key,names[used[key]],names[i]);
        break;
      }
      used[key]=i;
    }
    conflict->setText(msg);
    conflict->setVisible(!msg.isEmpty());
    buttons->button(QDialogButtonBox::Ok)->setEnabled(msg.isEmpty());
  };
  for(auto cb:combos)connect(cb,&QComboBox::currentIndexChanged,&d,validate);
  validate();
  connect(buttons,&QDialogButtonBox::accepted,&d,&QDialog::accept);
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

void Editor::numbers() {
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

void Editor::colorDialog() {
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

void Editor::applyLayer(){
  canvas->layer(canvas->selected,shown->isChecked(),locked->isChecked(),
                opacity->value(),titleEdit->text());
}

void Editor::arrangeDialog(){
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

void Editor::frameDialog(){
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
