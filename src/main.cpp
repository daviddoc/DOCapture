#include "canvas.h"
#include "capture.h"
#include "region.h"
#include <QtNetwork>
#include <functional>
#include <utility>

static QIcon toolIcon(int tool) {
  QIcon icon;
  for (auto state : {QIcon::Off, QIcon::On}) {
    QPixmap pix(48, 48);
    pix.fill(Qt::transparent);
    QPainter p(&pix);
    p.scale(2, 2);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(QColor(state == QIcon::Off ? "#afe6dc" : "#142228"), 1.8,
                  Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    switch (tool) {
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
  QSpinBox *delay = new QSpinBox, *stroke = new QSpinBox;
  QCheckBox *cursor = new QCheckBox("Incluir cursor"),
            *region = new QCheckBox("Seleccionar región"),
            *shortcut = new QCheckBox("Atajo global");
  QListWidget *layers = new QListWidget;
  QList<QPushButton *> tools;
  QPushButton *undoBtn, *redoBtn, *color;
  QSystemTrayIcon *tray = nullptr;
  bool dirty = false, busy = false;
  QStringList names = {"Mover",      "Recortar", "Flecha",    "Rectángulo",
                       "Elipse",     "Paso",     "Texto",     "Lápiz",
                       "Cubrir",     "Resaltar", "Bocadillo", "Pixelar",
                       "Desenfocar", "Foco",     "Lupa",      "Imagen"};
  QComboBox *styles = new QComboBox;
  QLabel *propertyHint = new QLabel;
  QScrollArea *toolArea = new QScrollArea;
  void refreshStyle() {
    QSignalBlocker block(styles);
    styles->clear();
    int i = canvas->selected;
    int t = i >= 0 ? canvas->doc().marks.at(i).type : canvas->tool;
    QString help;
    switch (t) {
    case Arrow:
      styles->addItems(
          {"Flecha simple", "Doble punta", "Discontinua", "Línea sin punta"});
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
      help = "Delimita una o varias zonas.";
      break;
    case Highlight:
      help = "Arrastra sobre el texto.";
      break;
    case Mosaic:
    case Blur:
      help = "El grosor regula la intensidad. Para ocultar datos usa Cubrir.";
      break;
    case Bubble:
    case Text:
      help = "Doble clic con Mover para editar.";
      break;
    case Cover:
      help = "Comprueba el PNG antes de compartir.";
      break;
    }
    styles->setVisible(styles->count() > 0);
    if (styles->count())
      styles->setCurrentIndex(i >= 0 ? canvas->doc().marks.at(i).variant
                                     : canvas->defaults[t]);
    propertyHint->setText(help);
    propertyHint->setVisible(!help.isEmpty());
  }
  void applyAppearance() {
    int px = cfg.value("icons", 20).toInt();
    bool labels = cfg.value("labels", true).toBool();
    for (int i = 0; i < tools.size(); i++) {
      auto b = tools[i];
      b->setText(labels ? names[i] : QString());
      b->setIconSize(QSize(px, px));
      b->setStyleSheet(labels ? "text-align:left;padding:4px 7px"
                              : "padding:5px");
    }
    toolArea->setFixedWidth((labels ? 130 : 38) + px);
  }
  void settingsDialog() {
    QDialog d(this);
    d.setWindowTitle("Preferencias del editor");
    QFormLayout form(&d);
    QSpinBox icon;
    icon.setRange(16, 32);
    icon.setValue(cfg.value("icons", 20).toInt());
    icon.setSuffix(" px");
    QCheckBox labels("Mostrar nombres de herramientas");
    labels.setChecked(cfg.value("labels", true).toBool());
    QSpinBox gap;
    gap.setRange(0, 500);
    gap.setValue(cfg.value("gap", 16).toInt());
    gap.setSuffix(" px");
    QSpinBox width;
    width.setRange(1, 36);
    width.setValue(cfg.value("width", 6).toInt());
    form.addRow("Tamaño de iconos", &icon);
    form.addRow(&labels);
    form.addRow("Espacio entre imágenes", &gap);
    form.addRow("Grosor al iniciar", &width);
    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    form.addRow(&buttons);
    connect(&buttons, &QDialogButtonBox::accepted, &d, &QDialog::accept);
    connect(&buttons, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    if (d.exec()) {
      cfg.setValue("icons", icon.value());
      cfg.setValue("labels", labels.isChecked());
      cfg.setValue("gap", gap.value());
      cfg.setValue("width", width.value());
      applyAppearance();
    }
  }
  void numbers() {
    if (canvas->doc().image.isNull())
      return;
    QDialog d(this);
    d.setWindowTitle("Numeración de pasos");
    QFormLayout form(&d);
    QComboBox format;
    format.addItems({"1, 2, 3…", "A, B, C…"});
    format.setCurrentIndex(canvas->doc().letters);
    QSpinBox first;
    first.setRange(1, 999);
    first.setValue(canvas->doc().first);
    form.addRow("Secuencia", &format);
    form.addRow("Posición inicial", &first);
    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    form.addRow(&buttons);
    connect(&buttons, &QDialogButtonBox::accepted, &d, &QDialog::accept);
    connect(&buttons, &QDialogButtonBox::rejected, &d, &QDialog::reject);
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
    d.setWindowTitle("Color del fondo");
    QFormLayout form(&d);
    QLabel preview;
    preview.setAlignment(Qt::AlignCenter);
    form.addRow(&preview);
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
    form.addRow("Brillo", &b);
    form.addRow("Contraste", &c);
    form.addRow("Saturación", &s);
    auto updateSample = [&] {
      mini.colors(b.value(), c.value(), s.value());
      preview.setPixmap(QPixmap::fromImage(mini.renderImage()));
    };
    updateSample();
    for (auto spin : {&b, &c, &s})
      connect(spin, &QSpinBox::valueChanged, &d, updateSample);
    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    form.addRow(&buttons);
    auto reset = buttons.addButton("Restablecer", QDialogButtonBox::ResetRole);
    connect(reset, &QPushButton::clicked, &d, [&] {
      b.setValue(0);
      c.setValue(0);
      s.setValue(0);
    });
    connect(&buttons, &QDialogButtonBox::accepted, &d, &QDialog::accept);
    connect(&buttons, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    if (d.exec())
      canvas->colors(b.value(), c.value(), s.value());
  }
  void combine() {
    auto paths = QFileDialog::getOpenFileNames(
        this, "Añadir imágenes", {},
        "Imágenes (*.png *.jpg *.jpeg *.bmp *.webp)");
    if (paths.isEmpty())
      return;
    QStringList modes = {"Superponer", "Añadir a la derecha", "Añadir debajo"};
    auto m = QInputDialog::getItem(this, "Composición", "Colocación", modes, 2,
                                   false);
    if (m.isEmpty())
      return;
    for (auto &path : paths) {
      QImageReader rd(path);
      rd.setAutoTransform(true);
      if (!canvas->insertImage(rd.read(), modes.indexOf(m),
                               cfg.value("gap", 16).toInt())) {
        QMessageBox::warning(this, "Composición",
                             "No se pudo añadir " + path +
                                 ". Comprueba el formato y el límite de 32 "
                                 "megapíxeles al ampliar el lienzo.");
        break;
      }
    }
  }
  using Fn = std::function<void()>;
  QPushButton *button(QBoxLayout *row, QString title, Fn fn,
                      QString keys = {}) {
    auto *b = new QPushButton(title);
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
  bool save(bool project) {
    if (canvas->doc().image.isNull())
      return false;
    auto ext = project ? ".docacap" : ".png";
    auto path = QFileDialog::getSaveFileName(
        this,
        project ? "Guardar proyecto con originales" : "Exportar imagen plana",
        "Captura-" + QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss") +
            ext,
        project ? "Proyecto (*.docacap)" : "Imagen (*.png)");
    if (path.isEmpty())
      return false;
    if (!path.endsWith(ext, Qt::CaseInsensitive))
      path += ext;
    QSaveFile f(path);
    bool ok = f.open(QIODevice::WriteOnly);
    if (ok && project) {
      auto data = canvas->project();
      ok = !data.isEmpty() && f.write(data) == data.size();
    } else if (ok)
      ok = canvas->renderImage().save(&f, "PNG");
    if (!ok || !f.commit()) {
      QMessageBox::warning(this, "Guardar", "No se pudo escribir el archivo.");
      return false;
    }
    if (project)
      dirty = false;
    sync();
    info("Guardado en " + path);
    return true;
  }
  void open() {
    auto path =
        QFileDialog::getOpenFileName(this, "Abrir", {},
                                     "Imagen o proyecto (*.docacap *.png *.jpg "
                                     "*.jpeg *.bmp *.webp);;Todos (*)");
    if (path.isEmpty() || !confirm())
      return;
    if (path.endsWith(".docacap", Qt::CaseInsensitive)) {
      QFile f(path);
      if (!f.open(QIODevice::ReadOnly) || f.size() > 256 * 1024 * 1024 ||
          !canvas->restore(f.readAll())) {
        info("Proyecto no válido o mayor de 256 MiB");
        return;
      }
    } else {
      QImageReader rd(path);
      rd.setAutoTransform(true);
      auto im = rd.read();
      if (im.isNull()) {
        info(rd.errorString());
        return;
      }
      canvas->load({im, {}});
    }
    dirty = false;
    sync();
  }
  void sync() {
    auto &doc = canvas->doc();
    setWindowTitle(QString(dirty ? "* " : "") + "DOCA Capture 0.3.0");
    undoBtn->setEnabled(canvas->canUndo());
    redoBtn->setEnabled(canvas->canRedo());
    for (int i = 0; i < tools.size(); i++)
      tools[i]->setChecked(canvas->tool == i);
    color->setStyleSheet("background:" + canvas->ink.name() + ";color:" +
                         (canvas->ink.lightness() > 130 ? "black" : "white"));
    stroke->setValue(canvas->widthPx);
    refreshStyle();
    QSignalBlocker block(layers);
    layers->clear();
    int n = 0;
    for (auto &m : doc.marks) {
      auto title = names[m.type];
      if (m.type == Step)
        title += " " + doc.label(n++);
      if (m.type == Text || m.type == Bubble)
        title += " · " + m.text.left(24);
      layers->insertItem(0, title);
    }
    if (canvas->selected >= 0)
      layers->setCurrentRow(doc.marks.size() - 1 - canvas->selected);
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
    screens->clear();
    screens->addItem("Monitor del cursor");
    for (auto s : qApp->screens())
      screens->addItem(s->name().isEmpty()
                           ? QString("Monitor %1").arg(screens->count())
                           : s->name());
    screens->setCurrentText(last);
  }
  void textFrom(bool pdf, QImage captured = {}) {
    auto exe = QStandardPaths::findExecutable(
        pdf ? "pdftotext" : "tesseract",
        {QCoreApplication::applicationDirPath() + "/tools"});
    if (exe.isEmpty())
      exe = QStandardPaths::findExecutable(pdf ? "pdftotext" : "tesseract");
    if (exe.isEmpty()) {
      QMessageBox::information(
          this, "Texto",
          pdf ? "Necesitas pdftotext de Poppler."
              : "Necesitas Tesseract y el idioma seleccionado.");
      return;
    }
    QStringList args;
    if (pdf) {
      auto f = QFileDialog::getOpenFileName(this, "Extraer texto digital", {},
                                            "PDF (*.pdf)");
      if (f.isEmpty())
        return;
      args = {f, "-"};
    } else {
      if (captured.isNull() && canvas->doc().image.isNull())
        return;
      auto lang = QInputDialog::getItem(this, "OCR local", "Idioma instalado",
                                        {"spa", "eng", "spa+eng"}, 0, false);
      if (lang.isEmpty())
        return;
      args = {"stdin", "stdout", "-l", lang};
    }
    auto p = new QProcess(this);
    auto progress =
        new QProgressDialog("Extrayendo texto…", "Cancelar", 0, 0, this);
    progress->setWindowModality(Qt::WindowModal);
    progress->setMinimumDuration(0);
    connect(progress, &QProgressDialog::canceled, p, &QProcess::kill);
    connect(p, &QProcess::errorOccurred, this, [=, this](auto error) {
      if (error == QProcess::FailedToStart) {
        info(p->errorString());
        progress->deleteLater();
        p->deleteLater();
      }
    });
    connect(
        p, &QProcess::finished, this,
        [=, this](int code, QProcess::ExitStatus exit) {
          bool stopped = progress->wasCanceled();
          progress->hide();
          progress->deleteLater();
          p->deleteLater();
          if (stopped)
            return;
          auto raw = QString::fromUtf8(p->readAllStandardOutput());
          if (code || exit != QProcess::NormalExit || raw.trimmed().isEmpty()) {
            auto err = QString::fromUtf8(p->readAllStandardError()).left(600);
            QMessageBox::information(
                this, "Texto",
                err.isEmpty()
                    ? "Sin texto digital. Prueba OCR sobre una imagen."
                    : err);
            return;
          }
          QDialog d(this);
          d.setWindowTitle("Revisar texto · Original y propuesta editable");
          d.resize(850, 510);
          auto l = new QVBoxLayout(&d);
          l->addWidget(
              new QLabel("Original a la izquierda. Revisa los guiones y los "
                         "saltos de la propuesta antes de copiar."));
          auto row = new QHBoxLayout;
          l->addLayout(row);
          auto source = new QPlainTextEdit(raw), out = new QPlainTextEdit;
          source->setReadOnly(true);
          row->addWidget(source);
          row->addWidget(out);
          auto clean = raw;
          clean.replace(QRegularExpression("(?<=\\p{L})-\\n(?=\\p{Ll})"), "");
          clean.replace(QRegularExpression("(?<!\\n)\\n(?!\\n)"), " ");
          out->setPlainText(clean);
          auto buttons = new QHBoxLayout;
          l->addLayout(buttons);
          for (auto t : {"Restaurar original", "Copiar propuesta", "Cerrar"}) {
            auto b = new QPushButton(t);
            buttons->addWidget(b);
            connect(b, &QPushButton::clicked, &d, [&, t] {
              if (QString(t) == "Restaurar original")
                out->setPlainText(raw);
              else if (QString(t) == "Copiar propuesta")
                qApp->clipboard()->setText(out->toPlainText());
              else
                d.accept();
            });
          }
          d.exec();
        });
    p->start(exe, args);
    if (!pdf) {
      QByteArray data;
      QBuffer buf(&data);
      buf.open(QIODevice::WriteOnly);
      (captured.isNull() ? canvas->renderImage() : captured).save(&buf, "PNG");
      p->write(data);
      p->closeWriteChannel();
    }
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
      p.setBrush(QColor("#71e4cf"));
      p.setPen(Qt::NoPen);
      p.drawRoundedRect(1, 1, 62, 62, 14, 14);
      p.setPen(QPen(QColor("#142228"), 7));
      p.drawEllipse(15, 15, 34, 34);
    }
    setWindowIcon(QIcon(logo));
    auto root = new QWidget;
    setCentralWidget(root);
    auto v = new QVBoxLayout(root);
    auto top = new QHBoxLayout;
    v->addLayout(top);
    top->addWidget(
        new QLabel("<b>DOCA <font color='#71e4cf'>Capture</font></b>"));
    top->addStretch();
    button(
        top, "Capturar", [this] { take(region->isChecked()); }, "Ctrl+N")
        ->setObjectName("primary");
    button(top, "Abrir", [this] { open(); }, "Ctrl+O");
    button(
        top, "Pegar",
        [this] {
          auto im = qApp->clipboard()->image();
          if (!im.isNull() && confirm())
            canvas->load({im, {}});
        },
        "Ctrl+V");
    button(
        top, "Copiar",
        [this] {
          if (!canvas->doc().image.isNull()) {
            qApp->clipboard()->setImage(canvas->renderImage());
            info("Imagen copiada");
          }
        },
        "Ctrl+C");
    button(top, "Proyecto", [this] { save(true); }, "Ctrl+S");
    button(
        top, "Exportar PNG", [this] { save(false); }, "Ctrl+Shift+S")
        ->setObjectName("primary");
    auto actions = new QHBoxLayout;
    v->addLayout(actions);
    button(actions, "+ Imágenes", [this] { combine(); }, "Ctrl+I");
    button(actions, "Color del fondo", [this] { colorDialog(); });
    button(actions, "Numeración", [this] { numbers(); });
    actions->addStretch();
    button(actions, "Duplicar", [this] { canvas->duplicate(); }, "Ctrl+D");
    button(actions, "Subir", [this] { canvas->reorder(1); });
    button(actions, "Bajar", [this] { canvas->reorder(-1); });
    button(actions, "Preferencias", [this] { settingsDialog(); });
    auto body = new QHBoxLayout;
    v->addLayout(body, 1);
    auto left = new QVBoxLayout;
    auto rail = new QWidget;
    rail->setLayout(left);
    left->setContentsMargins(0, 0, 3, 0);
    left->setSpacing(3);
    toolArea->setWidget(rail);
    toolArea->setWidgetResizable(true);
    toolArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    body->addWidget(toolArea);
    canvas->widthPx = qBound(1, cfg.value("width", 6).toInt(), 36);
    for (int t : {Arrow, Step, Box, Lens, Picture})
      canvas->defaults[t] =
          qBound(0, cfg.value(QString("style/%1").arg(t), 0).toInt(),
                 t == Step ? 2 : 3);
    for (int i = 0; i < Picture; i++) {
      auto b = button(left, names[i], [this, i] { canvas->use(i); });
      b->setCheckable(true);
      b->setIcon(toolIcon(i));
      b->setIconSize(QSize(20, 20));
      b->setStyleSheet("text-align:left;padding-left:9px");
      b->setToolTip(names[i]);
      b->setAccessibleName(names[i]);
      tools << b;
    }
    applyAppearance();
    left->addStretch();
    button(left, "Eliminar", [this] { canvas->erase(); }, "Delete");
    auto scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setWidget(canvas);
    body->addWidget(scroll, 1);
    auto right = new QWidget;
    right->setFixedWidth(217);
    auto box = new QVBoxLayout(right);
    box->setContentsMargins(5, 2, 5, 2);
    auto rightScroll = new QScrollArea;
    rightScroll->setFixedWidth(238);
    rightScroll->setWidgetResizable(true);
    rightScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    rightScroll->setWidget(right);
    body->addWidget(rightScroll);
    box->addWidget(new QLabel("<b>CAPTURA</b>"));
    monitors();
    screens->setVisible(!Capture::portal());
    box->addWidget(screens);
    connect(qApp, &QGuiApplication::screenAdded, this, [this] { monitors(); });
    connect(qApp, &QGuiApplication::screenRemoved, this,
            [this] { monitors(); });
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
      cursor->hide();
      shortcut->hide();
      auto help = new QLabel(
          "El portal gestiona el cursor.\nAtajo de KDE: usa --region");
      help->setWordWrap(true);
      box->addWidget(help);
    }
    box->addWidget(new QLabel("<b>ANOTACIÓN</b>"));
    auto style = new QHBoxLayout;
    box->addLayout(style);
    color = button(style, "Color", [this] {
      auto c = QColorDialog::getColor(canvas->ink, this);
      if (c.isValid()) {
        canvas->style(c, stroke->value());
        sync();
      }
    });
    stroke->setRange(1, 36);
    stroke->setSuffix(" px");
    style->addWidget(stroke);
    connect(stroke, &QSpinBox::editingFinished, this, [this] {
      if (stroke->value() != canvas->widthPx)
        canvas->style(canvas->ink, stroke->value());
    });
    box->addWidget(styles);
    propertyHint->setWordWrap(true);
    box->addWidget(propertyHint);
    connect(styles, &QComboBox::activated, this, [this](int value) {
      int i = canvas->selected,
          t = i >= 0 ? canvas->doc().marks.at(i).type : canvas->tool;
      cfg.setValue(QString("style/%1").arg(t), value);
      canvas->variant(t, value);
    });
    box->addWidget(new QLabel("Objetos"));
    layers->setMinimumHeight(78);
    box->addWidget(layers, 1);
    connect(layers, &QListWidget::currentRowChanged, this, [this](int r) {
      if (r >= 0)
        canvas->select(canvas->doc().marks.size() - 1 - r);
    });
    auto txt = new QHBoxLayout;
    box->addLayout(txt);
    button(txt, "OCR", [this] { textFrom(false); });
    button(txt, "Texto PDF", [this] { textFrom(true); });
    auto bottom = new QHBoxLayout;
    v->addLayout(bottom);
    undoBtn = button(bottom, "Deshacer", [this] { canvas->undo(); }, "Ctrl+Z");
    redoBtn = button(
        bottom, "Rehacer", [this] { canvas->undo(true); }, "Ctrl+Shift+Z");
    button(
        bottom, "Fijar",
        [this] {
          auto im = canvas->renderImage();
          if (!im.isNull())
            (new PinWindow(im))->show();
        },
        "Ctrl+Shift+F");
    bottom->addStretch();
    button(bottom, "−", [this] { canvas->adjust(.8); }, "Ctrl+-");
    button(bottom, "Ajustar", [this] { canvas->adjust(0); }, "Ctrl+0");
    button(bottom, "+", [this] { canvas->adjust(1.25); }, "Ctrl++");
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
      Region picker(img, img.size() == lastSize ? lastRect : QRect());
      if (target) {
        picker.setScreen(target);
        picker.move(target->geometry().topLeft());
      }
      picker.setWindowState(Qt::WindowFullScreen);
      int action = picker.exec();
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
                           [this] { cap.grab(target, cursor->isChecked()); });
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
      menu->addAction("Capturar región", this, [this] { take(true); });
      menu->addAction("Mostrar editor", this, [this] { reveal(); });
      menu->addAction("Salir", this, [this] { close(); });
      tray->setContextMenu(menu);
      tray->setToolTip("DOCA Capture");
      connect(tray, &QSystemTrayIcon::activated, this, [this](auto reason) {
        if (reason == QSystemTrayIcon::Trigger)
          reveal();
      });
      tray->show();
      button(bottom, "A bandeja", [this] { hide(); });
    }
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
    if (action == Region::Ocr) {
      textFrom(false, img);
      return;
    }
    if (action == Region::Save) {
      auto path = QFileDialog::getSaveFileName(this, "Guardar región",
                                               "Captura.png", "Imagen (*.png)");
      if (path.isEmpty())
        return;
      if (!path.endsWith(".png", Qt::CaseInsensitive)) {
        path += ".png";
        if (QFile::exists(path) &&
            QMessageBox::question(this, "Guardar",
                                  "¿Reemplazar " + path + "?") !=
                QMessageBox::Yes)
          return;
      }
      QSaveFile file(path);
      if (!file.open(QIODevice::WriteOnly) || !img.save(&file, "PNG") ||
          !file.commit())
        QMessageBox::warning(this, "Guardar", "No se pudo guardar la región.");
      else
        info("Guardado en " + path);
      return;
    }
    if (confirm()) {
      canvas->load({img, {}});
      if (!msg.isEmpty())
        info(msg);
    }
  }
  bool afterCrop = false;
  void reveal() {
    if (busy)
      return;
    if (isMaximized())
      showMaximized();
    else
      showNormal();
    raise();
    activateWindow();
  }
  void take(bool crop) {
    if (busy || QApplication::activeModalWidget())
      return;

    busy = true;
    afterCrop = crop;
    hide();
    QTimer::singleShot(300 + 1000 * delay->value(), this, [this] {
      int i = screens->currentIndex() - 1;
      auto s =
          i < 0 ? qApp->screenAt(QCursor::pos()) : qApp->screens().value(i);
      target = s ? s : qApp->primaryScreen();
      cap.grab(target, cursor->isChecked());
    });
  }
  void closeEvent(QCloseEvent *e) override {
    if (confirm()) {
      e->accept();
      qApp->quit();
    } else
      e->ignore();
  }
};
int main(int argc, char **argv) {
  QApplication app(argc, argv);
  app.setQuitOnLastWindowClosed(false);
  app.setApplicationName("DOCA-Capture");
  app.setStyle("Fusion");
  app.setStyleSheet(
      "QWidget{background:#1b212a;color:#ecf0f7;font-size:14px} "
      "QPushButton,QComboBox,QSpinBox{background:#2b3340;border:1px solid "
      "#394554;border-radius:6px;padding:7px} "
      "QPushButton:hover{background:#384757} "
      "QPushButton:checked,QPushButton#primary{background:#71e4cf;color:#"
      "102525} QPushButton:disabled{color:#838991} "
      "QListWidget,QPlainTextEdit,QLineEdit{background:#11161e;border:1px "
      "solid #364251;padding:4px} QListWidget::item{padding:5px} "
      "QListWidget::item:selected{background:#285651} QScrollArea{border:0}");
  auto args = app.arguments();
  if (args.contains("--check-screen")) {
    Capture cap(nullptr);
    int code = 1;
    QObject::connect(&cap, &Capture::ready, &app,
                     [&](QImage im, QString) { code = im.isNull() ? 1 : 0; });
    cap.grab(app.primaryScreen(), true);
    return code;
  }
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
  QByteArray cmd = args.contains("--region")    ? "region"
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
