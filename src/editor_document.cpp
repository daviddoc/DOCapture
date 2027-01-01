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

bool Editor::save(bool project,bool flattened) {
  if (canvas->doc().image.isNull()){info("Captura, abre o pega una imagen antes de guardar.");return false;}
  if(canvas->inGesture()){
    info("Termina el arrastre antes de guardar.");
    return false;
  }
  if(!project)return exportImage(canvas->renderImage());
  const auto &marks=canvas->doc().marks;
  if(!flattened && std::any_of(marks.cbegin(),marks.cend(),[](const Mark &m){return m.type==Cover;})){
    QMessageBox alert(QMessageBox::Warning,"El proyecto conserva los originales",
      "Quien abra el proyecto editable podrá quitar las coberturas. Para compartir, usa Archivo → Guardar copia aplanada o exporta la imagen. "
      "Los PNG automáticos de capturas y las copias de recuperación pueden contener los datos originales.",
      QMessageBox::Cancel,this);
    auto proceed=alert.addButton("Guardar editable",QMessageBox::AcceptRole);
    alert.setDefaultButton(QMessageBox::Cancel);
    alert.exec();
    if(alert.clickedButton()!=proceed)return false;
  }
  auto prefix=flattened?QString("Copia-aplanada-"):QString("Captura-");
  auto path=QFileDialog::getSaveFileName(this,flattened?"Guardar solo la imagen visible · Sin capas originales":"Guardar proyecto con originales",
    Portable::suggested("projects",prefix+QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss-zzz")+".docap"),"Proyecto (*.docap)");
  if(path.isEmpty())return false;
  auto target=ProjectPath::output(path);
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
  const auto data=flattened?canvas->flattenedProject():canvas->project();
  // Validate with the same decoder before replacing an existing project.
  Canvas check;
  if(data.isEmpty() || !check.restore(data)){
    QMessageBox::warning(this,"Guardar proyecto",
        "No se pudo validar el proyecto. El límite de guardado es 256 MiB. "
        "Reduce las imágenes o guarda una copia exportada. El archivo anterior se conserva.");
    return false;
  }
  if(flattened){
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
  Portable::remember(cfg,path);
  savedRevision=canvas->doc().revision;
  dirty = false;
  sync();
}
