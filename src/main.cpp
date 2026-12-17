#include "actionbar.h"
#include "canvas.h"
#include "capture.h"
#include "pdfview.h"
#include "projectpath.h"
#include "region.h"
#include "studio.h"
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
          {"Flecha simple", "Doble punta", "Discontinua", "Línea sin punta", "Flecha curva", "Conector en codo"});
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
  QPushButton *removeButton=nullptr;
  void applyAppearance() {
    int px = qBound(16,cfg.value("icons", 20).toInt(),32);
    bool labels = cfg.value("labels", true).toBool();
    for (int i = 0; i < tools.size(); i++) {
      auto b = tools[i];
      b->setText(labels ? names[i] : QString());
      b->setIconSize(QSize(px, px));
      b->setStyleSheet(labels ? "text-align:left;padding:4px 7px"
                              : "padding:5px");
    }
    int widest=0;
    for(auto b:tools) {
      b->ensurePolished();
      widest=qMax(widest,b->sizeHint().width());
    }
    removeButton->setText(labels?"Eliminar":QString());
    removeButton->setIcon(labels?QIcon():style()->standardIcon(QStyle::SP_TrashIcon));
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
    QComboBox marker;
    marker.addItems({"Cruz","Cuadrado","Cruz y cuadrado"});
    marker.setCurrentIndex(qBound(0,cfg.value("loupeMarker",0).toInt(),2));
    form.addRow("Mira de la lupa (X)",&marker);
    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    form.addRow(&buttons);
    connect(&buttons, &QDialogButtonBox::accepted, &d, &QDialog::accept);
    connect(&buttons, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    if (d.exec()) {
      cfg.setValue("loupeMarker",marker.currentIndex());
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
    d.setWindowTitle("Organizar capas");
    QVBoxLayout layout(&d);
    QLabel note("Marca las capas que quieras organizar. Para mover un grupo, arrastra uno de sus objetos con Mover.");
    note.setWordWrap(true);
    layout.addWidget(&note);
    QListWidget list;
    for(int row=0;row<layers->count();++row){
      auto item=new QListWidgetItem(layers->item(row)->text(),&list);
      const auto &m=canvas->doc().marks.at(layers->count()-1-row);
      item->setCheckState(row==layers->currentRow()?Qt::Checked:Qt::Unchecked);
      if(m.locked || m.type==Cover) item->setFlags(Qt::NoItemFlags);
    }
    layout.addWidget(&list);
    QComboBox action;
    action.addItems({"Alinear a la izquierda","Centrar en horizontal","Alinear a la derecha",
      "Alinear arriba","Centrar en vertical","Alinear abajo","Igualar espacios horizontales",
      "Igualar espacios verticales","Agrupar para mover","Desagrupar"});
    layout.addWidget(&action);
    QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
    layout.addWidget(&buttons);
    connect(&buttons,&QDialogButtonBox::rejected,&d,&QDialog::reject);
    connect(&buttons,&QDialogButtonBox::accepted,&d,[&]{
      QList<int> ids;
      for(int row=0;row<list.count();++row)
        if(list.item(row)->flags().testFlag(Qt::ItemIsEnabled) && list.item(row)->checkState()==Qt::Checked)
          ids<<list.count()-1-row;
      if(canvas->arrange(ids,action.currentIndex())) d.accept();
      else QMessageBox::information(&d,"Organizar","Selecciona dos capas visibles sin agrupar o tres con espacio suficiente para distribuir. Para desagrupar basta un miembro de un grupo desbloqueado.");
    });
    d.resize(410,410);
    d.exec();
  }
  void frameDialog(){
    if(canvas->doc().image.isNull()){info("Abre una captura primero.");return;}
    QDialog d(this);
    d.setWindowTitle("Marco degradado");
    QFormLayout form(&d);
    QSpinBox margin;
    margin.setRange(0,300);
    margin.setSuffix(" px");
    margin.setValue(canvas->doc().margin);
    margin.setSpecialValueText("Sin marco");
    form.addRow("Margen", &margin);
    QColor a=canvas->doc().start,b=canvas->doc().end;
    auto swatch=[&](QString label,QColor &c){
      auto btn=new QPushButton(c.name());
      auto paint=[btn,&c]{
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
    QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
    form.addRow(&buttons);
    connect(&buttons,&QDialogButtonBox::accepted,&d,&QDialog::accept);
    connect(&buttons,&QDialogButtonBox::rejected,&d,&QDialog::reject);
    if(d.exec()) canvas->backdrop(margin.value(),a,b);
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
  bool save(bool project) {
    if (canvas->doc().image.isNull())
      return false;
    auto ext = project ? ".docap" : ".png";
    auto path = QFileDialog::getSaveFileName(
        this,
        project ? "Guardar proyecto con originales" : "Exportar imagen plana",
        "Captura-" + QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss") +
            ext,
        project ? "Proyecto (*.docap)" : "Imagen (*.png)");
    if (path.isEmpty())
      return false;
    auto target =
        project ? ProjectPath::output(path)
                : (path.endsWith(ext, Qt::CaseInsensitive) ? path : path + ext);
    if (target != path && QFile::exists(target) &&
        QMessageBox::question(this, "Guardar", "¿Reemplazar " + target + "?",
                              QMessageBox::Yes | QMessageBox::No,
                              QMessageBox::No) != QMessageBox::Yes)
      return false;
    path = target;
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
        "*.jpeg *.bmp *.webp);;Todos (*)");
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
    setWindowTitle(QString(dirty ? "* " : "") + "DOCapture 0.12.0");
    undoBtn->setEnabled(canvas->canUndo());
    redoBtn->setEnabled(canvas->canRedo());
    for (int i = 0; i < tools.size(); i++)
      tools[i]->setChecked(canvas->tool == i);
    color->setStyleSheet("background:" + canvas->ink.name() + ";color:" +
                         (canvas->ink.lightness() > 130 ? "black" : "white"));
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
    opacity->setEnabled(shown->isEnabled() && mark->type!=Focus);
    opacity->setValue(mark?mark->opacity:100);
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
      if(m.locked) title="▣ "+title;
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
    if(!Capture::portal()) screens->addItem("Monitor del cursor");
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
    top->addWidget(new QLabel("<b>DO<font color='#60a5fa'>Capture</font></b>"));
    button(
        top, "Capturar", [this] { take(region->isChecked()); }, "Ctrl+N")
        ->setObjectName("primary");
    button(top, "PDF", [this] { openPdf(); }, "Ctrl+Shift+O");
    button(top, "Abrir", [this] { open(); }, "Ctrl+O");
    top->addStretch();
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
    auto actions = new ActionBar;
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
    toolArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    body->addWidget(toolArea);
    canvas->widthPx = qBound(1, cfg.value("width", 6).toInt(), 36);
    for (int t : {Arrow, Step, Box, Lens, Picture})
      canvas->defaults[t] =
          qBound(0, cfg.value(QString("style/%1").arg(t), 0).toInt(),
                 t == Step ? 2 : t==Arrow ? 5 : 3);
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
    auto section=[&](QString label,QString id,int stretch=0){
      auto heading=new QPushButton(label);
      heading->setObjectName("section");
      heading->setCheckable(true);
      heading->setAccessibleName(label);
      heading->setToolTip("Mostrar u ocultar " + label.toLower());
      inspector->addWidget(heading);
      auto panel=new QWidget;
      auto inner=new QVBoxLayout(panel);
      inner->setContentsMargins(2,0,2,1);
      inner->setSpacing(5);
      inspector->addWidget(panel,stretch);
      QString key="panels/"+id;
      auto change=[panel,heading](bool open){
        panel->setVisible(open);
        heading->setIcon(QIcon(open?":/ui/up.xpm":":/ui/down.xpm"));
        heading->setIconSize(QSize(12,8));
      };
      heading->setChecked(cfg.value(key,true).toBool());
      change(heading->isChecked());
      connect(heading,&QPushButton::toggled,this,[this,key,change,testing](bool open){
        change(open);
        if(!testing) cfg.setValue(key,open);
      });
      return inner;
    };
    auto box=section("Captura","capture");
    monitors();
    screens->setVisible(!Capture::portal());
    box->addWidget(screens);
    if(Capture::portal()){
      cursor->setParent(screens->parentWidget());
      bool native=Capture::kdeDirect();
      waylandMode=new QComboBox;
      waylandMode->setAccessibleName("Motor de captura en Wayland");
      waylandMode->addItem(native?"Auto · monitor activo":"Auto · escritorio",Capture::Automatic);
      if(native) {
        waylandMode->addItem("KWin · escritorio",Capture::Desktop);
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
      int saved=cfg.value("linuxCapture",cfg.value("kdeMode",0)).toInt();
      waylandMode->setCurrentIndex(qMax(0,waylandMode->findData(saved==Capture::Quick?0:saved)));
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
    box=section("Anotación","annotation");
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
    style->addWidget(stroke);
    stroke->setKeyboardTracking(false);
    connect(stroke, &QSpinBox::valueChanged, this, [this] {
      if (stroke->value() != canvas->widthPx)
        canvas->style(canvas->ink, stroke->value());
    });
    styles->setAccessibleName("Estilo de anotación");
    box->addWidget(styles);
    propertyHint->setWordWrap(true);
    box->addWidget(propertyHint);
    propertyHint->setStyleSheet("color:#b4c6df");
    connect(styles, &QComboBox::activated, this, [this](int value) {
      int i = canvas->selected,
          t = i >= 0 ? canvas->doc().marks.at(i).type : canvas->tool;
      cfg.setValue(QString("style/%1").arg(t), value);
      canvas->variant(t, value);
    });
    box=section("Capas","layers",1);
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
    box->addWidget(opacity);
    for(auto c:{shown,locked})
      connect(c,&QCheckBox::clicked,this,[this]{applyLayer();});
    opacity->setKeyboardTracking(false);
    connect(opacity,&QSpinBox::valueChanged,this,[this]{applyLayer();});
    connect(titleEdit,&QLineEdit::editingFinished,this,[this]{applyLayer();});
    auto organize=new QHBoxLayout;
    box->addLayout(organize);
    button(organize,"Organizar",[this]{arrangeDialog();},"Ctrl+Shift+G");
    button(organize,"Marco",[this]{frameDialog();});
    box=section("Texto y OCR","text");
    auto txt = new QHBoxLayout;
    box->addLayout(txt);
    button(
        txt, "Lens",
        [this] {
          TextTools::recognize(this, cfg, canvas->renderImage(), true);
        },
        "Ctrl+Shift+T");
    button(txt, "OCR",
           [this] { TextTools::recognize(this, cfg, canvas->renderImage()); });
    auto shortcuts = new QHBoxLayout;
    box->addLayout(shortcuts);
    button(
        shortcuts, "Copiar texto",
        [this] {
          if (TextTools::quickCopy(this, cfg, canvas->renderImage()))
            info("Texto copiado");
        },
        "Ctrl+Shift+Y");
    button(shortcuts, "PDF buscable", [this] {
      auto image = canvas->renderImage();
      if (!image.isNull())
        TextTools::searchable(this, cfg, {}, 1, [&](int) { return image; });
      else
        info("Abre una imagen para exportarla");
    });
    button(txt, "Texto PDF", [this] { TextTools::pdf(this, cfg); });
    auto moreText = new QHBoxLayout;
    box->addLayout(moreText);
    button(
        moreText, "Portapapeles", [this] { TextTools::clipboard(this, cfg); },
        "Ctrl+Shift+V");
    button(moreText, "Motores", [this] { TextTools::engines(this, cfg); });
    right->ensurePolished();
    int natural=0;
    for(int i=1;i<inspector->count();i+=2) {
      auto panel=inspector->itemAt(i)->widget();
      natural=qMax(natural,panel->layout()->minimumSize().width());
    }
    const auto fm=delay->fontMetrics();
    int panelWidth=std::max({260,natural+12,2*fm.horizontalAdvance("PDF buscable")+62,
                          fm.horizontalAdvance("Redondeado y sombra")+72});
    inspector->invalidate();
    panelWidth=qMax(panelWidth,right->minimumSizeHint().width()+10);
    rightScroll->setFixedWidth(panelWidth+this->style()->pixelMetric(QStyle::PM_ScrollBarExtent)+6);
    auto bottom = new ActionBar;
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
    auto panels=button(bottom,"Paneles",[this,rightScroll]{
      bool show=rightScroll->isHidden();
      rightScroll->setVisible(show);
      toolArea->setVisible(show);
    },"F6");
    panels->setToolTip("Mostrar u ocultar los paneles laterales · F6");
    button(
        bottom, "Studio",
        [this] {
          if (!busy)
            Studio::open(this);
        },
        "Ctrl+Shift+R")
        ->setObjectName("primary");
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
      picker.setWindowState(Qt::WindowFullScreen);
      int action = picker.exec();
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
      menu->addAction("Copiar texto de una región", this,
                      [this] { take(true, true); });
      menu->addAction("Capturar región", this, [this] { take(true); });
      auto endSession=menu->addAction("Detener sesión rápida",&cap,&Capture::stopRapid);
      endSession->setVisible(false);
      connect(&cap,&Capture::rapidChanged,endSession,[endSession](bool on,QString){endSession->setVisible(on);});
      menu->addAction("Mostrar editor", this, [this] { reveal(); });
      menu->addAction("Salir", this, [this] { close(); });
      tray->setContextMenu(menu);
      tray->setToolTip("DOCapture");
      connect(tray, &QSystemTrayIcon::activated, this, [this](auto reason) {
        if (reason == QSystemTrayIcon::Trigger)
          reveal();
      });
      tray->show();
      button(bottom, "A bandeja", [this] { hide(); });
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
  bool afterCrop = false, quickRegion = false;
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
  void take(bool crop, bool quick = false) {
    if (busy || QApplication::activeModalWidget())
      return;

    busy = true;
    afterCrop = crop;
    quickRegion = quick;
    hide();
    QTimer::singleShot(300 + 1000 * delay->value(), this, [this] {
      int i = screens->currentIndex() - (Capture::portal()?0:1);
      auto s =
          i < 0 ? qApp->screenAt(QCursor::pos()) : qApp->screens().value(i);
      target = s ? s : qApp->primaryScreen();
      cap.grab(target, cursor->isChecked(),waylandMode?waylandMode->currentData().toInt():Capture::Automatic);
    });
  }
  void closeEvent(QCloseEvent *e) override {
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
  )CSS");
  auto args = app.arguments();
  if(args.contains("--check-interface")){
    app.setFont(QFont(QFontDatabase::systemFont(QFontDatabase::FixedFont)));
    Editor w(true);
    return w.checkInterface()?0:1;
  }
  if (args.contains("--check-studio")) {
    QTimer::singleShot(350, [] {
      if (auto d = qApp->activeModalWidget())
        d->close();
    });
    Studio::open(nullptr);
    return 0;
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
  QByteArray cmd = args.contains("--ocr")       ? "ocr"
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
