#include "lens.h"
#include "texttools.h"
namespace TextTools {
static QString executable(QSettings &cfg, QString name) {
  QString custom = cfg.value("text/" + name).toString();
  if (!custom.isEmpty())
    return QFileInfo(custom).isFile() && QFileInfo(custom).isExecutable()
               ? custom
               : QString();
  auto exe = QStandardPaths::findExecutable(
      name, {QCoreApplication::applicationDirPath() + "/tools"});
  return exe.isEmpty() ? QStandardPaths::findExecutable(name) : exe;
}
void engines(QWidget *owner, QSettings &cfg) {
  QDialog dialog(owner);
  dialog.setWindowTitle("Herramientas locales de texto");
  dialog.resize(720, 280);
  auto form = new QFormLayout(&dialog);
  auto intro =
      new QLabel("Deja las rutas vacías para buscar en tools y en el sistema. "
                 "Selecciona solo ejecutables de confianza. La carpeta de "
                 "idiomas debe contener los archivos .traineddata.");
  intro->setWordWrap(true);
  form->addRow(intro);
  QMap<QString, QLineEdit *> editors;
  for (QString key : QStringList{"tesseract", "pdftotext", "pdftoppm",
                                 "pdfimages", "tessdata"}) {
    auto edit = new QLineEdit(cfg.value("text/" + key).toString());
    editors[key] = edit;
    auto row = new QHBoxLayout;
    row->addWidget(edit);
    auto path = key == "tessdata" ? QString() : executable(cfg, key);
    edit->setPlaceholderText(key == "tessdata" ? "Idiomas del sistema"
                             : path.isEmpty()  ? "Sin detectar"
                                               : path);
    auto choose = new QPushButton("Buscar");
    row->addWidget(choose);
    form->addRow(key, row);
    QObject::connect(choose, &QPushButton::clicked, &dialog, [&, key, edit] {
      auto s =
          key == "tessdata"
              ? QFileDialog::getExistingDirectory(&dialog, "Carpeta de idiomas")
              : QFileDialog::getOpenFileName(&dialog, "Localizar " + key);
      if (!s.isEmpty())
        edit->setText(s);
    });
  }
  QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
  form->addRow(&buttons);
  QObject::connect(&buttons, &QDialogButtonBox::accepted, &dialog,
                   &QDialog::accept);
  QObject::connect(&buttons, &QDialogButtonBox::rejected, &dialog,
                   &QDialog::reject);
  if (dialog.exec())
    for (auto it = editors.begin(); it != editors.end(); ++it)
      cfg.setValue("text/" + it.key(), it.value()->text().trimmed());
}
bool run(QWidget *parent, QSettings &cfg, const QString &name, QStringList args,
         const QByteArray &input, QByteArray &output, QString label) {
  auto path = executable(cfg, name);
  if (path.isEmpty()) {
    QMessageBox::information(
        parent, "Motor local",
        "No se encuentra " + name +
            ". Selecciona su ubicación en Texto → Motores.");
    return false;
  }
  QProgressDialog progress(label, "Cancelar", 0, 0, parent);
  progress.setWindowModality(Qt::ApplicationModal);
  progress.setMinimumDuration(0);
  progress.setAutoClose(false);
  QProcess process;
  QEventLoop loop;
  QTimer timer;
  timer.setSingleShot(true);
  bool cancelled = false, timeout = false;
  if (name == "tesseract") {
    auto dir = cfg.value("text/tessdata").toString();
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
  timer.start(180000);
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
                         timeout ? "Se alcanzó el límite de tres minutos."
                         : err.isEmpty() ? process.errorString()
                                         : err);
    return false;
  }
  output = process.readAllStandardOutput();
  return true;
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
  auto options = languages(QString::fromUtf8(ids));
  if (options.isEmpty()) {
    QMessageBox::information(owner, "OCR",
                             "No se detectan modelos. Revisa la carpeta "
                             "tessdata en Texto → Motores.");
    return;
  }
  QDialog d(owner);
  d.setWindowTitle(lens ? "DOCapture Lens" : "OCR local · Tesseract");
  auto root = new QVBoxLayout(&d);
  QLabel image;
  image.setFixedSize(550, 250);
  image.setAlignment(Qt::AlignCenter);
  image.setStyleSheet("background:#10141b");
  root->addWidget(&image);
  auto form = new QFormLayout;
  root->addLayout(form);
  QComboBox lang, mode, filter, rotation;
  lang.addItems(options);
  lang.setCurrentText(cfg.value("text/lang", "spa").toString());
  form->addRow("Idioma del texto", &lang);
  mode.addItems(
      {"Automático", "Bloque uniforme", "Una línea", "Texto disperso"});
  mode.setCurrentIndex(qBound(0, cfg.value("text/mode", 0).toInt(), 3));
  form->addRow("Distribución", &mode);
  filter.addItems(
      {"Original", "Grises", "Invertir en grises", "Blanco y negro · Otsu"});
  filter.setCurrentIndex(qBound(0, cfg.value("text/filter", 0).toInt(), 3));
  form->addRow("Preparación", &filter);
  rotation.addItems({"Sin giro", "90°", "180°", "270°"});
  form->addRow("Giro horario", &rotation);
  QCheckBox automatic("Detectar orientación con Tesseract (OSD)");
  automatic.setEnabled(QString::fromUtf8(ids)
                           .split('\n')
                           .filter(QRegularExpression("^osd\\s*$"))
                           .size() > 0);
  const bool hasOsd = automatic.isEnabled();
  if (!hasOsd)
    automatic.setText("Detección automática no disponible · falta osd");
  QObject::connect(&automatic, &QCheckBox::toggled, &d, [&](bool on) {
    if (on) {
      rotation.setCurrentIndex(0);
      mode.setCurrentIndex(0);
    }
    rotation.setDisabled(on);
    mode.setDisabled(on);
  });
  form->addRow(&automatic);
  QCheckBox enlarge("Ampliar 2× antes de reconocer");
  enlarge.setEnabled(qint64(input.width()) * input.height() <= 8000000);
  enlarge.setChecked(enlarge.isEnabled() &&
                     cfg.value("text/large", false).toBool());
  form->addRow(&enlarge);
  QCheckBox interactive("Lens · Seleccionar texto sobre la imagen");
  interactive.setChecked(lens);
  form->addRow(&interactive);
  QObject::connect(&interactive, &QCheckBox::toggled, &automatic, [&](bool on) {
    if (on)
      automatic.setChecked(false);
    automatic.setEnabled(!on && hasOsd);
  });
  if (lens)
    automatic.setEnabled(false);
  auto preview = [&] {
    auto thumb =
        input.scaled(550, 550, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    image.setPixmap(QPixmap::fromImage(
        prepare(thumb, filter.currentIndex(), rotation.currentIndex(), false)
            .scaled(image.size(), Qt::KeepAspectRatio,
                    Qt::SmoothTransformation)));
  };
  QObject::connect(&filter, &QComboBox::currentIndexChanged, &d, preview);
  QObject::connect(&rotation, &QComboBox::currentIndexChanged, &d, preview);
  preview();
  QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
  buttons.button(QDialogButtonBox::Ok)->setText("Reconocer");
  root->addWidget(&buttons);
  QObject::connect(&buttons, &QDialogButtonBox::accepted, &d, &QDialog::accept);
  QObject::connect(&buttons, &QDialogButtonBox::rejected, &d, &QDialog::reject);
  if (!d.exec())
    return;
  cfg.setValue("text/lang", lang.currentText());
  cfg.setValue("text/mode", mode.currentIndex());
  cfg.setValue("text/filter", filter.currentIndex());
  cfg.setValue("text/large", enlarge.isChecked());
  auto im = prepare(input, filter.currentIndex(), rotation.currentIndex(),
                    enlarge.isChecked());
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
      lang.currentText(),
      "--psm",
      QString::number(automatic.isChecked() ? 1 : psm[mode.currentIndex()])};
  if (interactive.isChecked())
    args << "-c" << "tessedit_create_tsv=1";
  if (!run(owner, cfg, "tesseract", args, data, output,
           "Reconociendo texto en el equipo…"))
    return;
  if (interactive.isChecked())
    OcrLens::show(owner, im, output);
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
