#include "portable.h"
#include "deskew.h"
#include "dialogs.h"
#include "models.h"
#include "lens.h"
#include "texttools.h"
#include <QPdfDocument>
#include <QPdfSelection>
namespace TextTools {
static QString automaticPath(QString name){
  auto base=QCoreApplication::applicationDirPath();
  QStringList folders{base+"/tools"};
#ifdef Q_OS_WIN
  folders<<base;
#endif
  auto exe=QStandardPaths::findExecutable(name,folders);
  return exe.isEmpty()?QStandardPaths::findExecutable(name):exe;
}
static QString executable(QSettings &cfg, QString name) {
  QString custom = Portable::get(cfg,"text/" + name).toString();
  if (!custom.isEmpty())
    return QFileInfo(custom).isFile() && QFileInfo(custom).isExecutable()
               ? custom
               : QString();
  return automaticPath(name);
}
void engines(QWidget *owner, QSettings &cfg) {
  QDialog dialog(owner);
  auto root=Dialogs::root(dialog,"Motores e idiomas",705,505);
  root->addWidget(Dialogs::label("Deja una ruta vacía para buscar automáticamente en tools y en el sistema. Elige solo ejecutables de confianza."));
  auto tabs=new QTabWidget;
  root->addWidget(tabs,1);
  auto ocr=Dialogs::page(tabs,"Reconocimiento");
  auto pdf=Dialogs::page(tabs,"Herramientas PDF");
  QMap<QString,QLineEdit*> editors;
  auto pathField=[&](QVBoxLayout *page,QString key,QString title){
    page->addWidget(Dialogs::label(title,"subhead"));
    auto row=new QHBoxLayout;
    page->addLayout(row);
    auto edit=new QLineEdit(Portable::get(cfg,"text/"+key).toString());
    editors[key]=edit;
    edit->setAccessibleName(title);
    edit->setClearButtonEnabled(true);
    bool dir=key=="tessdata";
    auto detected=dir?QString():automaticPath(key);
    edit->setPlaceholderText(dir?"Idiomas del sistema":detected.isEmpty()?"Detección automática":detected);
    row->addWidget(edit,1);
    auto browse=new QPushButton("Buscar…");
    browse->setAutoDefault(false);
    browse->setAccessibleName("Buscar "+key);
    row->addWidget(browse);
    auto status=Dialogs::label("");
    page->addWidget(status);
    auto inspect=[=]{
      auto chosen=edit->text().trimmed();
      auto path=chosen.isEmpty()?detected:chosen;
      edit->setToolTip(path);
      if(dir && path.isEmpty()){status->setText("Se usará la carpeta de Tesseract.");return;}
      if(path.isEmpty()){status->setText("Sin detectar. Configura la ruta si necesitas esta función.");return;}
      if(dir){
        int count=QDir(path).entryList({"*.traineddata"},QDir::Files|QDir::Readable).size();
        status->setText(count?QString("Archivos de idioma disponibles: %1").arg(count):"No hay archivos .traineddata legibles en esta carpeta.");
      }else{
        QFileInfo file(path);
        status->setText(file.isFile() && file.isExecutable()?
          (chosen.isEmpty()?"Ejecutable detectado":"Ruta válida"):"No se encuentra un ejecutable válido en esa ruta.");
      }
    };
    QObject::connect(edit,&QLineEdit::textChanged,status,inspect);
    inspect();
    QObject::connect(browse,&QPushButton::clicked,&dialog,[&dialog,edit,key,dir]{
      auto path=dir?QFileDialog::getExistingDirectory(&dialog,"Carpeta de idiomas"):
                    QFileDialog::getOpenFileName(&dialog,"Localizar "+key);
      if(!path.isEmpty()) edit->setText(path);
    });
  };
  pathField(ocr,"tesseract","Tesseract · Texto en imágenes");
  pathField(ocr,"tessdata","Carpeta de idiomas");
  ocr->addStretch();
  pathField(pdf,"pdftotext","pdftotext · Extraer texto");
  pathField(pdf,"pdftoppm","pdftoppm · Convertir páginas");
  pathField(pdf,"pdfimages","pdfimages · Extraer imágenes");
  pdf->addStretch();
  Dialogs::footer(dialog,root,"Guardar");
  if(dialog.exec())
    for(auto it=editors.begin();it!=editors.end();++it)
      Portable::put(cfg,"text/"+it.key(),it.value()->text().trimmed());
}
bool run(QWidget *parent, QSettings &cfg, const QString &name, QStringList args,
         const QByteArray &input, QByteArray &output, QString label,
         QString directory) {
  auto path = executable(cfg, name);
  if (path.isEmpty()) {
    QMessageBox::information(
        parent, "Motor local",
        "No se encuentra " + name +
            ". Selecciona su ubicación en Texto y OCR → Motores.");
    return false;
  }
  QProgressDialog progress(label, "Cancelar", 0, 0, parent);
  progress.setWindowModality(Qt::ApplicationModal);
  progress.setMinimumDuration(0);
  progress.setAutoClose(false);
  QProcess process;
  if (!directory.isEmpty())
    process.setWorkingDirectory(directory);
  QEventLoop loop;
  QTimer timer;
  timer.setSingleShot(true);
  bool cancelled = false, timeout = false;
  std::unique_ptr<QTemporaryDir> staged;
  if (name == "tesseract") {
    auto dir=Models::dataPath(cfg,path);
    const int flag=args.indexOf("-l");
    if(flag>=0){
      const auto codes=args.value(flag+1).split('+');
      if(std::any_of(codes.begin(),codes.end(),[&](const auto &id){return !Models::active(cfg,id).isEmpty();})){
        if(dir.isEmpty())dir=cfg.property("discoveredTessdata").toString();
        staged=std::make_unique<QTemporaryDir>();
        const auto err=Models::stage(cfg,codes,dir,staged->path(),
          args.contains("--psm")&&args.value(args.indexOf("--psm")+1)=="1",args.contains("tessedit_create_pdf=1"));
        if(!err.isEmpty()){progress.hide();QMessageBox::warning(parent,"Preparar idiomas",err);return false;}
        dir=staged->path();
      }
    }
    if (!dir.isEmpty()) {
      auto env = QProcessEnvironment::systemEnvironment();
      env.insert("TESSDATA_PREFIX", dir);
      process.setProcessEnvironment(env);
    }
  }
  QObject::connect(&progress, &QProgressDialog::canceled, &loop, [&] {
    cancelled = true;
    process.kill();
  });
  QObject::connect(&timer, &QTimer::timeout, &loop, [&] {
    timeout = true;
    process.kill();
  });
  QObject::connect(&process, &QProcess::finished, &loop, &QEventLoop::quit);
  QObject::connect(&process, &QProcess::errorOccurred, &loop,
                   [&](QProcess::ProcessError e) {
                     if (e == QProcess::FailedToStart)
                       loop.quit();
                   });
  QObject::connect(&process, &QProcess::started, &loop, [&] {
    if (cancelled || timeout) {
      process.kill();
      return;
    }
    if (!input.isEmpty())
      process.write(input);
    process.closeWriteChannel();
  });
  timer.start(directory.isEmpty() ? 180000 : 1800000);
  process.start(path, args);
  if (process.state() != QProcess::NotRunning)
    loop.exec();
  timer.stop();
  progress.hide();
  if (cancelled)
    return false;
  if (timeout || process.error() == QProcess::FailedToStart ||
      process.exitCode() != 0 || process.exitStatus() != QProcess::NormalExit) {
    auto err =
        QString::fromUtf8(process.readAllStandardError()).trimmed().left(650);
    QMessageBox::warning(parent, name,
                         timeout ? "Se agotó el tiempo de procesamiento."
                         : err.isEmpty() ? process.errorString()
                                         : err);
    return false;
  }
  output = process.readAllStandardOutput();
  if(name=="tesseract"&&args.contains("--list-langs")){
    const auto header=QString::fromUtf8(output).section('\n',0,0);
    const auto detected=header.section('"',1,1);
    cfg.setProperty("discoveredTessdata",QDir::isAbsolutePath(detected)&&QFileInfo(detected).isDir()?detected:QString());
  }
  return true;
}
void models(QWidget *owner,QSettings &cfg){
  QByteArray ids;
  if(!executable(cfg,"tesseract").isEmpty()){
    if(!run(owner,cfg,"tesseract",{"--list-langs"},{},ids,"Buscando idiomas…"))return;
  }else{
    QMessageBox::information(owner,"Motor OCR","Puedes instalar modelos. Para reconocer texto, configura Tesseract en Texto y OCR → Motores.");
  }
  manageModels(owner,cfg,ids);
}
static QString languageLabel(const QString &id){return Models::label(id);}
static QString languageFor(QWidget *owner, QSettings &cfg, bool prompt) {
  QByteArray result;
  if (!run(owner, cfg, "tesseract", {"--list-langs"}, {}, result,
           "Comprobando idiomas…"))
    return {};
  auto langs = Models::options(cfg,result);
  if (langs.isEmpty()) {
    QMessageBox::warning(owner, "OCR",
                         "No hay idiomas disponibles. Revisa Texto y OCR → Motores.");
    return {};
  }
  auto current = cfg.value("text/lang", "spa").toString();
  if (!prompt && langs.contains(current))
    return current;
  QStringList labels;
  for(const auto &code:langs) labels<<languageLabel(code);
  auto label=QInputDialog::getItem(owner,"OCR local","Idioma del texto",labels,
                                   qMax(0,int(langs.indexOf(current))),false);
  auto chosen=langs.value(labels.indexOf(label));
  if (!chosen.isEmpty())
    cfg.setValue("text/lang", chosen);
  return chosen;
}
bool quickCopy(QWidget *owner, QSettings &cfg, QImage image) {
  if (image.isNull()) {
    QMessageBox::information(owner, "OCR",
                             "Abre una imagen o captura una región.");
    return false;
  }
  auto lang = languageFor(owner, cfg, false);
  if (lang.isEmpty())
    return false;
  image.setDevicePixelRatio(1);
  auto prepared =
      prepare(image, qBound(0, cfg.value("text/filter", 0).toInt(), 3), 0,
              cfg.value("text/large", false).toBool());
  QByteArray png, output;
  QBuffer buffer(&png);
  buffer.open(QIODevice::WriteOnly);
  if (!prepared.save(&buffer, "PNG")) {
    QMessageBox::warning(owner, "OCR", "Error al preparar la imagen.");
    return false;
  }
  const int psm[] = {3, 6, 7, 11};
  int mode = qBound(0, cfg.value("text/mode", 0).toInt(), 3);
  if (!run(owner, cfg, "tesseract",
           {"stdin", "stdout", "-l", lang, "--psm", QString::number(psm[mode])},
           png, output, "Reconociendo texto…"))
    return false;
  auto text = QString::fromUtf8(output).trimmed();
  if (text.isEmpty()) {
    QMessageBox::information(
        owner, "OCR", "No se detectó texto. El portapapeles no ha cambiado.");
    return false;
  }
  qApp->clipboard()->setText(text);
  return true;
}
void searchable(QWidget *owner, QSettings &cfg, QString source, int count,
                std::function<QImage(int)> render) {
  if (count < 1)
    return;
  auto lang = languageFor(owner, cfg, true);
  if (lang.isEmpty())
    return;
  QString name =
      source.isEmpty() ? "Captura" : QFileInfo(source).completeBaseName();
  auto path = QFileDialog::getSaveFileName(
      owner, "PDF buscable · Copia de imágenes con OCR", name + "-OCR.pdf",
      "PDF (*.pdf)", nullptr, QFileDialog::DontConfirmOverwrite);
  if (path.isEmpty())
    return;
  if (!path.endsWith(".pdf", Qt::CaseInsensitive))
    path += ".pdf";
  if (!source.isEmpty() && QFileInfo(source) == QFileInfo(path)) {
    QMessageBox::warning(owner, "PDF",
                         "Elige otro archivo para conservar el original.");
    return;
  }
  if (QFile::exists(path) &&
      QMessageBox::question(owner, "PDF", "¿Reemplazar " + path + "?",
                            QMessageBox::Yes | QMessageBox::No,
                            QMessageBox::No) != QMessageBox::Yes)
    return;
  QTemporaryDir temp;
  auto error = [&] {
    QMessageBox::warning(
        owner, "PDF buscable",
        "No se pudo completar el PDF. Comprueba el espacio disponible, los "
        "idiomas y el archivo pdf.ttf de Tesseract.");
  };
  if (!temp.isValid())
    return error();
  QFile list(temp.filePath("pages.txt"));
  if (!list.open(QIODevice::WriteOnly))
    return error();
  QProgressDialog task("Preparando imágenes…", "Cancelar", 0, count, owner);
  task.setWindowModality(Qt::WindowModal);
  task.setMinimumDuration(0);
  for (int i = 0; i < count; ++i) {
    task.setValue(i);
    qApp->processEvents();
    if (task.wasCanceled())
      return;
    auto img = render(i);
    if (img.isNull()) {
      task.hide();
      return error();
    }
    auto page = QString("p%1.png").arg(i);
    auto line = page.toUtf8() + "\n";
    if (!prepare(img, 0, 0, false).save(temp.filePath(page), "PNG") ||
        list.write(line) != line.size()) {
      task.hide();
      return error();
    }
  }
  task.hide();
  if (!list.flush())
    return error();
  list.close();
  QByteArray output;
  if (!run(owner, cfg, "tesseract",
           {"pages.txt", "document", "-l", lang, "--dpi", "250", "-c",
            "tessedit_create_pdf=1"},
           {}, output, "Creando PDF buscable…", temp.path()))
    return;
  auto generated = temp.filePath("document.pdf");
  QPdfDocument check(nullptr);
  if (check.load(generated) != QPdfDocument::Error::None ||
      check.pageCount() != count)
    return error();
  int searchablePages = 0;
  for (int i = 0; i < count; i++)
    if (!check.getAllText(i).text().trimmed().isEmpty())
      ++searchablePages;
  check.close();
  if (!searchablePages) {
    QMessageBox::warning(
        owner, "PDF",
        "No se reconoció texto. El archivo de destino no ha cambiado.");
    return;
  }
  if (searchablePages < count &&
      QMessageBox::question(owner, "PDF",
                            QString("Solo %1 de %2 páginas tienen texto "
                                    "reconocido. ¿Guardar la copia completa?")
                                .arg(searchablePages)
                                .arg(count)) != QMessageBox::Yes)
    return;
  QFile input(generated);
  QSaveFile file(path);
  if (!input.open(QIODevice::ReadOnly) || !file.open(QIODevice::WriteOnly))
    return error();
  while (!input.atEnd()) {
    auto chunk = input.read(1024 * 1024);
    if (chunk.isEmpty() || file.write(chunk) != chunk.size())
      return error();
  }
  if (!file.commit())
    return error();
  QMessageBox::information(
      owner, "PDF buscable",
      QString("Se ha guardado la copia con OCR en %1").arg(path));
}

void recognize(QWidget *owner, QSettings &cfg, QImage input, bool lens) {
  if (input.isNull()) {
    QMessageBox::information(
        owner, "OCR",
        "Abre una imagen, selecciona una región o usa Texto → Portapapeles.");
    return;
  }
  input.setDevicePixelRatio(1);
  QByteArray ids;
  if (!run(owner, cfg, "tesseract", {"--list-langs"}, {}, ids,
           "Buscando idiomas…"))
    return;
  auto options=Models::options(cfg,ids);
  if(options.isEmpty()){
    manageModels(owner,cfg,ids);
    options=Models::options(cfg,ids);
    if(options.isEmpty())return;
  }
  QDialog d(owner);
  auto root=Dialogs::root(d,lens?"DOCapture Lens":"Reconocer texto",950,525);
  auto row=new QHBoxLayout;
  root->addLayout(row,1);
  Dialogs::Preview image;
  row->addWidget(&image,1);
  auto area=new QScrollArea;
  area->setFixedWidth(qBound(332,d.fontMetrics().horizontalAdvance("Ampliar 2× para OCR")+70,420));
  row->addWidget(area);
  auto optionsCol=Dialogs::scroll(area);
  auto form=Dialogs::form(optionsCol);
  QComboBox lang, mode, filter, rotation;
  lang.setAccessibleName("Idioma del texto");
  lang.setObjectName("ocrLanguage");
  form->addRow(new QLabel("Idioma del texto"));
  form->addRow(&lang);
  auto missing=Dialogs::label("");
  auto manager=new QPushButton("Modelos e idiomas…");
  auto mix=new QPushButton("Combinar…");
  auto access=new QHBoxLayout;
  manager->setAutoDefault(false);mix->setAutoDefault(false);
  access->addWidget(manager);access->addWidget(mix);
  form->addRow(access);
  auto configure=new QPushButton("Configurar motor…");
  configure->setAutoDefault(false);
  form->addRow(missing);
  form->addRow(configure);
  mode.addItems(
      {"Automático", "Bloque uniforme", "Una línea", "Texto disperso"});
  mode.setCurrentIndex(qBound(0, cfg.value("text/mode", 0).toInt(), 3));
  form->addRow(new QLabel("Distribución"));
  mode.setAccessibleName("Distribución");
  form->addRow(&mode);
  filter.addItems(
      {"Original", "Grises", "Invertir en grises", "Blanco y negro · Otsu"});
  filter.setCurrentIndex(qBound(0, cfg.value("text/filter", 0).toInt(), 3));
  form->addRow(new QLabel("Preparación"));
  filter.setAccessibleName("Preparación");
  form->addRow(&filter);
  rotation.addItems({"Sin giro", "90°", "180°", "270°"});
  form->addRow("Giro horario", &rotation);
  QCheckBox automatic("Detectar orientación");
  bool hasOsd=false;
  QObject::connect(&automatic, &QCheckBox::toggled, &d, [&](bool on) {
    if (on) {
      rotation.setCurrentIndex(0);
      mode.setCurrentIndex(0);
    }
    rotation.setDisabled(on);
    mode.setDisabled(on);
  });
  form->addRow(&automatic);
  QCheckBox deskew("Enderezar texto");
  deskew.setToolTip("Corrige inclinaciones de hasta 8° en la copia para OCR.");
  deskew.setChecked(cfg.value("lens/deskew",false).toBool());
  form->addRow(&deskew);
  QCheckBox enlarge("Ampliar 2× para OCR");
  enlarge.setEnabled(qint64(input.width()) * input.height() <= 8000000);
  enlarge.setChecked(enlarge.isEnabled() &&
                     cfg.value("text/large", false).toBool());
  form->addRow(&enlarge);
  QCheckBox interactive("Seleccionar con Lens");
  interactive.setChecked(lens);
  form->addRow(&interactive);
  QObject::connect(&interactive, &QCheckBox::toggled, &automatic, [&](bool on) {
    if (on)
      automatic.setChecked(false);
    automatic.setEnabled(!on && hasOsd);
  });
  auto refreshLanguages=[&]{
    QString preferred=cfg.value("text/lang","spa").toString();
    lang.clear();
    for(const auto &id:options) lang.addItem(languageLabel(id),id);
    lang.setCurrentIndex(qMax(0,lang.findData(preferred)));
    hasOsd=QString::fromUtf8(ids).split('\n').filter(QRegularExpression("^osd\\s*$")).size()>0;
    if(!hasOsd) automatic.setChecked(false);
    automatic.setEnabled(hasOsd && !interactive.isChecked());
    automatic.setToolTip(hasOsd?"":"Se necesita el modelo osd de Tesseract.");
    bool noSpanish=!options.contains("spa");
    missing->setVisible(noSpanish);
    configure->setVisible(noSpanish);
    missing->setText("Falta español. Descárgalo en Modelos e idiomas o revisa la carpeta de Tesseract.");
    mix->setEnabled(options.size()>=2);
    if(auto buttons=d.findChild<QDialogButtonBox*>())
      buttons->button(QDialogButtonBox::Ok)->setEnabled(!options.isEmpty());
  };
  refreshLanguages();
  QObject::connect(manager,&QPushButton::clicked,&d,[&]{
    auto before=cfg.value("text/lang");
    auto current=lang.currentData();
    manageModels(&d,cfg,ids);
    options=Models::options(cfg,ids);
    refreshLanguages();
    if(before==cfg.value("text/lang")&&lang.findData(current)>=0)lang.setCurrentIndex(lang.findData(current));
  });
  QObject::connect(mix,&QPushButton::clicked,&d,[&]{
    QDialog select(&d);
    auto layout=Dialogs::root(select,"Combinar idiomas",440,450);
    layout->addWidget(Dialogs::label("Marca de dos a cuatro idiomas. El primero tendrá prioridad. Desmarca los que no necesites para acelerar la lectura."));
    auto choices=new QListWidget;
    choices->setAccessibleName("Idiomas activos");layout->addWidget(choices,1);
    auto codes=lang.currentData().toString().split('+',Qt::SkipEmptyParts);
    for(const auto &code:options)if(!code.contains('+')&&!codes.contains(code))codes.append(code);
    const auto picked=lang.currentData().toString().split('+');
    for(const auto &code:codes){
      auto item=new QListWidgetItem(languageLabel(code)+" · "+code,choices);
      item->setData(Qt::UserRole,code);
      item->setCheckState(picked.contains(code)?Qt::Checked:Qt::Unchecked);
    }
    auto ok=Dialogs::footer(select,layout,"Combinar")->button(QDialogButtonBox::Ok);
    QStringList checked;
    auto update=[&]{
      checked.clear();
      for(int i=0;i<choices->count();i++)
        if(choices->item(i)->checkState()==Qt::Checked)checked<<choices->item(i)->data(Qt::UserRole).toString();
      ok->setEnabled(checked.size()>=2&&checked.size()<=4);
    };
    QObject::connect(choices,&QListWidget::itemChanged,&select,update);update();
    if(!select.exec())return;
    auto id=checked.join('+');
    if(lang.findData(id)<0)lang.addItem(languageLabel(id),id);
    lang.setCurrentIndex(lang.findData(id));
  });
  QObject::connect(configure,&QPushButton::clicked,&d,[&]{
    engines(&d,cfg);
    ids.clear();
    if(!run(&d,cfg,"tesseract",{"--list-langs"},{},ids,"Buscando idiomas…")) ids.clear();
    options=Models::options(cfg,ids);
    refreshLanguages();
    if(auto buttons=d.findChild<QDialogButtonBox*>())
      buttons->button(QDialogButtonBox::Ok)->setEnabled(!options.isEmpty());
  });
  auto help=Dialogs::label("");
  optionsCol->addWidget(help);
  optionsCol->addStretch();
  auto explain=[&]{
    help->setText(interactive.isChecked()?"Marca una o varias zonas sobre la imagen después de reconocer el texto.":"Revisa las correcciones y edita el texto antes de copiarlo.");
  };
  QObject::connect(&interactive,&QCheckBox::toggled,&d,explain);
  explain();
  double angle=0;
  auto preview = [&] {
    auto thumb =
        input.scaled(1100,850,Qt::KeepAspectRatio,Qt::SmoothTransformation);
    auto prepared=prepare(thumb,filter.currentIndex(),rotation.currentIndex(),false);
    angle=deskew.isChecked()?OcrLens::correction(prepared):0;
    deskew.setText(angle?QString("Enderezar texto · %1°").arg(angle,0,'f',1):QString("Enderezar texto"));
    image.display(OcrLens::straighten(prepared,angle));
  };
  QObject::connect(&deskew,&QCheckBox::toggled,&d,preview);
  QObject::connect(&filter, &QComboBox::currentIndexChanged, &d, preview);
  QObject::connect(&rotation, &QComboBox::currentIndexChanged, &d, preview);
  preview();
  Dialogs::footer(d,root,"Reconocer");
  if (!d.exec())
    return;
  const auto code=lang.currentData().toString();
  if(code.isEmpty()) return;
  cfg.setValue("text/lang",code);
  cfg.setValue("text/mode", mode.currentIndex());
  cfg.setValue("text/filter", filter.currentIndex());
  if(enlarge.isEnabled()) cfg.setValue("text/large", enlarge.isChecked());
  auto im = prepare(input, filter.currentIndex(), rotation.currentIndex(),
                    enlarge.isChecked());
  cfg.setValue("lens/deskew",deskew.isChecked());
  if(angle){
    im=OcrLens::straighten(im,angle);
    if(im.isNull()){
      QMessageBox::warning(owner,"OCR","Imagen demasiado grande para enderezarla. Reduce el tamaño o desactiva la corrección.");
      return;
    }
  }
  QByteArray data, output;
  QBuffer buf(&data);
  buf.open(QIODevice::WriteOnly);
  if (!im.save(&buf, "PNG")) {
    QMessageBox::warning(owner, "OCR", "No se pudo preparar la imagen.");
    return;
  }
  const int psm[] = {3, 6, 7, 11};
  QStringList args{
      "stdin",
      "stdout",
      "-l",
      code,
      "--psm",
      QString::number(automatic.isChecked() ? 1 : psm[mode.currentIndex()])};
  if (interactive.isChecked())
    args << "-c" << "tessedit_create_tsv=1";
  if (!run(owner, cfg, "tesseract", args, data, output,
           "Reconociendo texto en el equipo…"))
    return;
  if (interactive.isChecked())
    OcrLens::show(owner, im, output, cfg);
  else
    review(owner, QString::fromUtf8(output), "OCR · " + lang.currentText());
}
void pdf(QWidget *owner, QSettings &cfg) {
  auto path =
      QFileDialog::getOpenFileName(owner, "Abrir PDF", {}, "PDF (*.pdf)");
  if (path.isEmpty())
    return;
  QStringList choices = {"Extraer texto digital del documento",
                         "OCR de una página escaneada"};
  auto choice = QInputDialog::getItem(owner, "Lectura de PDF", "Método",
                                      choices, 0, false);
  if (choice.isEmpty())
    return;
  QByteArray data;
  if (choice == choices[0]) {
    if (!run(owner, cfg, "pdftotext",
             {"-enc", "UTF-8", "-eol", "unix", path, "-"}, {}, data,
             "Extrayendo el texto del PDF…"))
      return;
    auto raw = QString::fromUtf8(data);
    if (!raw.trimmed().isEmpty()) {
      auto pages = raw.split('\f');
      if (pages.last().isEmpty())
        pages.removeLast();
      QStringList empty;
      for (int i = 0; i < pages.size(); ++i)
        if (pages[i].trimmed().isEmpty())
          empty << QString::number(i + 1);
      if (!empty.isEmpty())
        QMessageBox::information(
            owner, "PDF mixto",
            "Páginas sin texto digital: " + empty.join(", ") +
                ". Puedes abrirlas con OCR de una página.");
      review(owner, raw, "PDF · " + QFileInfo(path).fileName());
      return;
    }
    if (QMessageBox::question(
            owner, "PDF escaneado",
            "No hay texto digital. ¿Reconocer una página mediante OCR?") !=
        QMessageBox::Yes)
      return;
  }
  bool ok = false;
  auto page = QString::number(QInputDialog::getInt(
      owner, "OCR de PDF", "Número de página", 1, 1, 100000, 1, &ok));
  if (!ok)
    return;
  if (!run(owner, cfg, "pdftoppm",
           {"-f", page, "-l", page, "-singlefile", "-scale-to", "2900", "-png",
            path},
           {}, data, "Preparando la página " + page + "…"))
    return;
  auto im = QImage::fromData(data, "PNG");
  if (im.isNull()) {
    QMessageBox::warning(owner, "PDF", "No se pudo leer esa página.");
    return;
  }
  recognize(owner, cfg, im);
}
void clipboard(QWidget *owner, QSettings &cfg) {
  auto clip = qApp->clipboard();
  auto image = clip->image();
  auto text = clip->text();
  if (!image.isNull() && !text.trimmed().isEmpty()) {
    auto answer = QMessageBox::question(
        owner, "Portapapeles", "Hay texto e imagen. ¿Usar la imagen para OCR?",
        QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel);
    if (answer == QMessageBox::Cancel)
      return;
    if (answer == QMessageBox::No)
      image = {};
  }
  if (!image.isNull())
    recognize(owner, cfg, image);
  else if (!text.trimmed().isEmpty())
    review(owner, text, "Portapapeles");
  else
    QMessageBox::information(owner, "Portapapeles",
                             "Copia una imagen o un texto para revisarlo.");
}
} // namespace TextTools
