#include "canvas.h"
#include "capture.h"
#include <QtNetwork>
#include <functional>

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
            *region = new QCheckBox("Recortar después"),
            *shortcut = new QCheckBox("Ctrl + Mayús + 7");
  QListWidget *layers = new QListWidget;
  QList<QPushButton *> tools;
  QPushButton *undoBtn, *redoBtn, *color;
  QSystemTrayIcon *tray = nullptr;
  bool dirty = false, busy = false;
  QStringList names = {"Mover", "Recortar", "Flecha", "Rectángulo", "Elipse",
                       "Paso",  "Texto",    "Lápiz",  "Cubrir"};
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
    setWindowTitle(QString(dirty ? "* " : "") + "DOCA Capture 0.1.0");
    undoBtn->setEnabled(canvas->canUndo());
    redoBtn->setEnabled(canvas->canRedo());
    for (int i = 0; i < tools.size(); i++)
      tools[i]->setChecked(canvas->tool == i);
    color->setStyleSheet("background:" + canvas->ink.name() + ";color:" +
                         (canvas->ink.lightness() > 130 ? "black" : "white"));
    stroke->setValue(canvas->widthPx);
    QSignalBlocker block(layers);
    layers->clear();
    int n = 0;
    for (auto &m : doc.marks) {
      auto title = names[m.type];
      if (m.type == Step)
        title += " " + QString::number(++n);
      if (m.type == Text)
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
      screens->addItem(s->name());
    screens->setCurrentText(last);
  }
  void textFrom(bool pdf) {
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
      if (canvas->doc().image.isNull())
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
      canvas->renderImage().save(&buf, "PNG");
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
    auto body = new QHBoxLayout;
    v->addLayout(body, 1);
    auto left = new QVBoxLayout;
    body->addLayout(left);
    for (int i = 0; i < names.size(); i++) {
      auto b = button(left, names[i], [this, i] { canvas->use(i); });
      b->setCheckable(true);
      tools << b;
    }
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
    body->addWidget(right);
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
          cfg.value(pair.second, pair.first == shortcut).toBool());
      connect(pair.first, &QCheckBox::toggled, this,
              [this, pair](bool v) { cfg.setValue(pair.second, v); });
    }
    if (Capture::portal()) {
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
    box->addWidget(new QLabel("Objetos · de delante a atrás"));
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
      busy = false;
      reveal();
      if (!img.isNull()) {
        canvas->load({img, {}});
        if (afterCrop)
          canvas->use(Crop);
      }
      if (!msg.isEmpty())
        info(msg);
    });
    sync();
    if (testing)
      return;
    if (!Capture::portal()) {
      auto activate = [this](bool on) {
        if (!cap.hotkey(on)) {
          shortcut->setChecked(false);
          info("Atajo ocupado. Puedes invocar --region desde el sistema.");
        }
      };
      connect(shortcut, &QCheckBox::toggled, this, activate);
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
  bool afterCrop = false;
  void reveal() {
    showNormal();
    raise();
    activateWindow();
  }
  void take(bool crop) {
    if (busy || QApplication::activeModalWidget())
      return;
    if (dirty) {
      reveal();
      if (!confirm())
        return;
    }
    busy = true;
    afterCrop = crop;
    hide();
    QTimer::singleShot(300 + 1000 * delay->value(), this, [this] {
      int i = screens->currentIndex() - 1;
      auto s =
          i < 0 ? qApp->screenAt(QCursor::pos()) : qApp->screens().value(i);
      cap.grab(s ? s : qApp->primaryScreen(), cursor->isChecked());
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
