#include "editor.h"
#include "dialogs.h"
#include "formats.h"
#include "projectpath.h"
#include "pdfview.h"
#include <algorithm>
#include <utility>

bool Editor::readyForOutput(){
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

void Editor::copyImage(){
  if(!readyForOutput())return;
  const auto image=canvas->renderImage();
  if(image.isNull()){info("No se pudo preparar la imagen. Se conserva el portapapeles.");return;}
  qApp->clipboard()->setImage(image);
  info("Imagen copiada");
}

void Editor::discardSnapshots(){
  if(!testingUI && !recovery.clear())info("No se pudieron eliminar todas las copias de recuperación.");
}

void Editor::setRecovery(int seconds){
  recoveryTimer.stop();
  if(seconds>0 && !testingUI)recoveryTimer.start(seconds*1000);
  else discardSnapshots();
}

void Editor::recoveryOptions(){
  QDialog d(this);
  auto layout=Dialogs::root(d,"Recuperación automática",520,340);
  layout->addWidget(Dialogs::label("Conserva las tres últimas revisiones con cambios. Las copias incluyen las imágenes originales, incluso las zonas cubiertas. Al guardar, cambiar de documento o cerrar normalmente se eliminan las copias de la sesión."));
  QComboBox period;
  period.setAccessibleName("Intervalo de recuperación");
  for(int n:{0,15,30,60,120,300})period.addItem(n?QString("Cada %1 segundos").arg(n):QString("Desactivada"),n);
  period.setCurrentIndex(qMax(0,period.findData(cfg.value("recoverySeconds",30).toInt())));
  layout->addWidget(&period);
  auto location=Dialogs::label(QDir::toNativeSeparators(Portable::recovery()));
  location->setTextInteractionFlags(Qt::TextSelectableByMouse);
  layout->addWidget(location);layout->addStretch();
  Dialogs::footer(d,layout,"Aplicar");
  if(!d.exec())return;
  auto seconds=period.currentData().toInt();
  cfg.setValue("recoverySeconds",seconds);setRecovery(seconds);
}

bool Editor::recover(bool startup){
  auto files=recovery.available();
  if(files.isEmpty()){
    if(!startup)info("No hay copias pendientes de sesiones anteriores.");
    return false;
  }
  QDialog d(this);
  auto root=Dialogs::root(d,"Recuperar trabajo",560,390);
  root->addWidget(Dialogs::label("Se encontraron copias locales de sesiones anteriores. Al guardar el proyecto recuperado se retira solo la revisión elegida. Las demás se conservan hasta que las elimines."));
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

void Editor::combine() {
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

bool Editor::confirm() {
  if (!dirty)
    return true;
  auto r = QMessageBox::question(
      this, "Proyecto modificado",
      "¿Guardar el proyecto editable antes de continuar?",
      QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
      QMessageBox::Save);
  return r == QMessageBox::Discard || (r == QMessageBox::Save && save(true));
}

bool Editor::exportImage(const QImage &im){
  if(im.isNull()){info("Abre una imagen para exportarla");return false;}
  QStringList filters={"PNG (*.png)","JPEG (*.jpg *.jpeg)","WebP (*.webp)","PDF (*.pdf)"};
  QStringList extensions={"png","jpg","webp","pdf"};
  QString filter=filters.at(qBound(0,cfg.value("export/format",0).toInt(),3));
  auto path=QFileDialog::getSaveFileName(this,"Exportar imagen",
    Portable::suggested("captures","Captura-"+QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss")),filters.join(";;"),&filter);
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
  Portable::remember(cfg,path);
  info("Exportado a "+path);
  return true;
}

bool Editor::save(bool project,bool flattened,bool saveAs) {
  if (canvas->doc().image.isNull()){info("Captura, abre o pega una imagen antes de guardar.");return false;}
  if(canvas->inGesture()){
    info("Termina el arrastre antes de guardar.");
    return false;
  }
  if(!project)return exportImage(canvas->renderImage());
  const auto &marks=canvas->doc().marks;
  if(!flattened && std::any_of(marks.cbegin(),marks.cend(),[](const Mark &m){return m.type==Cover || m.type==Mosaic || m.type==Blur;})){
    QMessageBox alert(QMessageBox::Warning,"El proyecto conserva los originales",
      "Quien abra el proyecto editable podrá recuperar la imagen original. Para compartir, usa Archivo → Guardar copia aplanada o exporta la imagen. "
      "Los PNG automáticos de capturas y las copias de recuperación pueden contener los datos originales.",
      QMessageBox::Cancel,this);
    auto proceed=alert.addButton("Guardar editable",QMessageBox::AcceptRole);
    alert.setDefaultButton(QMessageBox::Cancel);
    alert.exec();
    if(alert.clickedButton()!=proceed)return false;
  }
  const auto stamp=QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss-zzz");
  QString path=flattened || saveAs ? QString() : svgPath;
  if(!path.isEmpty() && QFileInfo(path).lastModified()!=svgModified){
    QMessageBox::information(this,"Cambios externos","El SVG ha cambiado en disco. Guarda una copia con otro nombre.");
    path.clear();
  }
  if(path.isEmpty())path=QFileDialog::getSaveFileName(this,flattened?"Guardar solo la imagen visible":"Guardar proyecto SVG editable",
    Portable::suggested(flattened?"captures":"projects","Captura-"+stamp+(flattened?".png":".svg")),
    flattened?"Imagen PNG (*.png)":"SVG de DOCapture (*.svg)");
  if(path.isEmpty())return false;
  auto target=flattened?(path.endsWith(".png",Qt::CaseInsensitive)?path:path+".png"):ProjectPath::output(path);
  if(!flattened && target==svgPath && QFileInfo(target).lastModified()!=svgModified){
    info("El proyecto cambió en disco. Elige otro nombre.");return false;
  }
  if(flattened && QFile::exists(target)){
    QMessageBox::warning(this,"Copia aplanada","Elige un nombre nuevo. No se reemplazará ningún proyecto existente.");
    return false;
  }
  if (target != path && QFile::exists(target) &&
      QMessageBox::question(this, "Guardar", "¿Reemplazar " + target + "?",
                            QMessageBox::Yes | QMessageBox::No,
                            QMessageBox::No) != QMessageBox::Yes)
    return false;
  path = target;
  const auto revision=canvas->doc().revision;
  if(flattened){
    QByteArray data;
    QBuffer png(&data);
    if(!png.open(QIODevice::WriteOnly) || !canvas->renderImage().save(&png,"PNG")){
      info("No se pudo generar la imagen PNG.");return false;
    }
    QTemporaryFile copy(QFileInfo(path).absolutePath()+"/.docapture-XXXXXX");
    if(!copy.open() || copy.write(data)!=data.size() || !copy.flush() || !copy.rename(path)){
      QMessageBox::warning(this,"Copia aplanada","No se pudo crear la copia. Elige un nombre nuevo y comprueba los permisos.");
      return false;
    }
    copy.setAutoRemove(false);
    Portable::remember(cfg,path);
    info("Copia aplanada guardada. El editable y los originales locales se conservan.");
    return true;
  }
  const auto data=canvas->project(); // encode validates the SVG before committing.
  if(data.isEmpty()){
    QMessageBox::warning(this,"Guardar SVG","No se pudo validar el proyecto. El archivo previo se conserva. Comprueba el tamaño y las capas.");
    return false;
  }
  if(data.contains("<docap:scene") && QMessageBox::question(this,"Proyecto SVG avanzado",
     "DOCapture conservará los objetos y originales. Otros programas verán una vista renderizada. ¿Guardar?",
      QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Yes)!=QMessageBox::Yes)return false;
  QSaveFile f(path);
  bool ok = f.open(QIODevice::WriteOnly) && f.write(data)==data.size();
  if (!ok || !f.commit()) {
    QMessageBox::warning(this, "Guardar", "No se pudo escribir el archivo.");
    return false;
  }
  discardSnapshots();
  bool retained=false;
  if(!restoredFrom.isEmpty()){
    if(QFileInfo(restoredFrom)!=QFileInfo(path) && QFile::exists(restoredFrom))
      retained=!QFile::remove(restoredFrom);
    restoredFrom.clear();
  }
  svgPath=path;svgModified=QFileInfo(path).lastModified();
  savedRevision=revision;
  dirty = false;
  sync();
  Portable::remember(cfg,path);
  if(retained)info("Proyecto guardado. No se pudo retirar la copia recuperada.");
  else info("Proyecto editable guardado con originales · " + path);
  return true;
}

void Editor::openPdf(QString path) {
  if (path.isEmpty())
    path = QFileDialog::getOpenFileName(this, "Abrir PDF", {}, "PDF (*.pdf)");
  if (path.isEmpty())
    return;
  auto img = PdfView::open(this, cfg, path);
  if (!img.isNull() && confirm()){
    canvas->load({img, {}});
    Portable::remember(cfg,path);
  }
}

void Editor::open(QString path) {
  if(path.isEmpty())path = QFileDialog::getOpenFileName(
      this, "Abrir", Portable::root(),
      "Imagen, PDF o proyecto (*.pdf *.svg *.png *.jpg "
      "*.jpeg *.bmp *.webp *.heic *.heif);;Todos (*)");
  if (path.endsWith(".pdf", Qt::CaseInsensitive)) {
    openPdf(path);
    return;
  }
  if(path.endsWith(".svg",Qt::CaseInsensitive)){
    QFile file(path);
    QString reason;
    Canvas preview;
    if(!file.open(QIODevice::ReadOnly) || file.size()>Canvas::maxSvgBytes ||
       !preview.restoreSvg(file.read(Canvas::maxSvgBytes+1),reason)){
      QMessageBox::warning(this,"Abrir SVG de DOCapture",reason.isEmpty()?
        "No se puede leer el SVG o supera 256 MiB.":reason);
      return;
    }
    if(!confirm())return;
    canvas->load(preview.doc());
    svgPath=path;svgModified=QFileInfo(file).lastModified();
    Portable::remember(cfg,path);
    savedRevision=canvas->doc().revision;
    dirty=false;
    sync();
    info("Proyecto SVG abierto.");
    return;
  }
  if (path.isEmpty() || !confirm())
    return;
  {
    QString error;
    auto im = Formats::read(path,error);
    if (im.isNull()) {
      QMessageBox::warning(this,"Abrir",error);
      return;
    }
    canvas->load({im, {}});
  }
  Portable::remember(cfg,path);
  savedRevision=canvas->doc().revision;
  dirty = false;
  sync();
}

