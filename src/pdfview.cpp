#include "dialogs.h"
#include "actionbar.h"
#include "pdfview.h"
#include "texttools.h"
#include <QPdfSelection>

namespace PdfView {
QList<int> pages(const QString &spec, int count) {
  QList<int> out;
  QSet<int> seen;
  static const QRegularExpression pattern(
      R"(^\s*([0-9]+)(?:\s*-\s*([0-9]+))?\s*$)");
  for (auto part : spec.split(',')) {
    auto m = pattern.match(part);
    int first = m.captured(1).toInt(),
        last = m.captured(2).isEmpty() ? first : m.captured(2).toInt();
    if (!m.hasMatch() || first < 1 || last < first || last > count)
      return {};
    for (int i = first - 1; i < last; i++)
      if (!seen.contains(i)) {
        out << i;
        seen.insert(i);
      }
  }
  return out;
}
QImage render(QPdfDocument &pdf, int page, int edge, QRectF region) {
  if (page < 0 || page >= pdf.pageCount() || edge < 1)
    return {};
  auto size = pdf.pagePointSize(page);
  if (size.isEmpty())
    return {};
  edge = qMin(edge, 4096);
  auto image =
      pdf.render(page, size.scaled(edge, edge, Qt::KeepAspectRatio).toSize());
  if (image.isNull())
    return {};
  if (!region.isNull()) {
    auto r =
        QRectF(region.x() * image.width(), region.y() * image.height(),
               region.width() * image.width(), region.height() * image.height())
            .toAlignedRect()
            .intersected(image.rect());
    if (r.isEmpty())
      return {};
    image = image.copy(r);
  }
  QPainter p(&image);
  p.setCompositionMode(QPainter::CompositionMode_DestinationOver);
  p.fillRect(image.rect(), Qt::white);
  p.end();
  return image;
}
class Sheet : public QLabel {
  QPointF anchor;
  void track(QPointF end) {
    if (textMode)
      selectText(anchor, end);
    else
      region = QRectF(anchor, end).normalized();
    update();
  }
  QPointF relative(QPointF p) {
    return {qBound(0., p.x() / width(), 1.), qBound(0., p.y() / height(), 1.)};
  }
  void mousePressEvent(QMouseEvent *e) override {
    if (e->button() == Qt::LeftButton) {
      anchor = relative(e->position());
      clearRegion();
    }
  }
  void mouseMoveEvent(QMouseEvent *e) override {
    if (e->buttons() & Qt::LeftButton) {
      track(relative(e->position()));
      update();
    }
  }
  void mouseReleaseEvent(QMouseEvent *e) override {
    if (e->button() == Qt::LeftButton) {
      track(relative(e->position()));
      if (!textMode &&
          (region.width() * width() < 4 || region.height() * height() < 4))
        clearRegion();
      update();
    }
  }
  void paintEvent(QPaintEvent *e) override {
    QLabel::paintEvent(e);
    if (textMode) {
      QPainter painter(this);
      painter.setPen(Qt::NoPen);
      painter.setBrush(QColor(96, 165, 250, 100));
      painter.scale(width(), height());
      for (auto &poly : highlights)
        painter.drawPolygon(poly);
      return;
    }
    if (region.isEmpty())
      return;
    QRectF r(region.x() * width(), region.y() * height(),
             region.width() * width(), region.height() * height());
    QPainter p(this);
    QPainterPath shade;
    shade.addRect(rect());
    shade.addRect(r);
    p.fillPath(shade, QColor(10, 25, 40, 115));
    p.setPen(QPen(QColor("#2563eb"), 3));
    p.drawRect(r);
  }

public:
  bool textMode = false;
  QList<QPolygonF> highlights;
  std::function<void(QPointF, QPointF)> selectText;
  QString selected;
  QRectF region;
  void clearRegion() {
    selected.clear();
    highlights.clear();
    region = {};
    update();
  }
};
QImage open(QWidget *owner, QSettings &cfg, const QString &path) {
  QPdfDocument pdf(nullptr);
  if (pdf.load(path) != QPdfDocument::Error::None || !pdf.pageCount()) {
    QMessageBox::warning(
        owner, "DOCapture",
        "No se puede leer el PDF. Comprueba si está protegido o dañado.");
    return {};
  }
  QDialog d(owner);
  d.setWindowTitle("DOCapture · " + QFileInfo(path).fileName());
  d.setWindowFlag(Qt::WindowMaximizeButtonHint);
  d.resize(QSize(1160, 810).boundedTo(
      owner->screen()->availableGeometry().size() * 0.92));
  auto root=new QVBoxLayout(&d);
  auto bar=new ActionBar;
  root->addLayout(bar);
  auto row=new QHBoxLayout;
  root->addLayout(row,1);
  QListWidget list;
  list.setFixedWidth(129);
  list.setIconSize({94, 110});
  list.setViewMode(QListView::IconMode);
  list.setGridSize({112, 139});
  list.setMovement(QListView::Static);
  list.setFlow(QListView::TopToBottom);
  list.setWrapping(false);
  list.setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
  list.setAccessibleName("Miniaturas");
  for (int i = 0; i < pdf.pageCount(); ++i)
    (new QListWidgetItem(QString::number(i + 1), &list))
        ->setSizeHint({110, 137});
  row->addWidget(&list);
  auto center = new QVBoxLayout;
  row->addLayout(center, 1);

  QSpinBox number;
  number.setRange(1, pdf.pageCount());
  number.setPrefix("Página ");
  number.setSuffix(" / " + QString::number(pdf.pageCount()));
  number.setKeyboardTracking(false);
  bar->addWidget(&number);
  auto button = [&](QBoxLayout *box, QString label, auto fn) {
    auto b = new QPushButton(label);
    b->setAutoDefault(false);
    box->addWidget(b);
    QObject::connect(b, &QPushButton::clicked, &d, fn);
    return b;
  };
  auto pageButton=[&](int direction){
    auto b=button(bar,"",[&,direction]{number.stepBy(direction);});
    QPixmap icon(32,32);icon.fill(Qt::transparent);
    QPainter painter(&icon);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(QColor("#b9d8ff"),3,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
    painter.drawPolyline(QPolygon{{16-4*direction,7},{16+5*direction,16},{16-4*direction,25}});
    painter.end();
    b->setIcon(QIcon(icon));
    b->setAccessibleName(direction>0?"Página siguiente":"Página anterior");
    b->setToolTip(b->accessibleName());
    auto update=[b,&number,direction]{b->setEnabled(direction>0?number.value()<number.maximum():number.value()>1);};
    QObject::connect(&number,&QSpinBox::valueChanged,b,update);
    update();
  };
  pageButton(-1);pageButton(1);
  auto thumbsToggle=button(bar,"Miniaturas",[&]{list.setVisible(list.isHidden());});
  thumbsToggle->setCheckable(true);
  thumbsToggle->setChecked(d.width()>=900);
  list.setVisible(thumbsToggle->isChecked());
  bar->addStretch();
  QScrollArea area;
  center->addWidget(&area, 1);
  area.setAlignment(Qt::AlignCenter);
  auto sheet = new Sheet;
  sheet->setCursor(Qt::CrossCursor);
  sheet->setStyleSheet("padding:0;border:0");
  area.setWidget(sheet);
  double zoom = 1;
  auto page = [&] { return number.value() - 1; };
  sheet->selectText = [&](QPointF a, QPointF b) {
    auto size = pdf.pagePointSize(page());
    if (size.isEmpty())
      return;
    auto point = [&](QPointF p) {
      return QPointF(p.x() * size.width(), p.y() * size.height());
    };
    auto selection = pdf.getSelection(page(), point(a), point(b));
    sheet->selected = selection.text();
    sheet->highlights.clear();
    auto transform =
        QTransform::fromScale(1. / size.width(), 1. / size.height());
    for (const auto &poly : selection.bounds())
      sheet->highlights << transform.map(poly);
  };
  auto showPage = [&] {
    auto fit = pdf.pagePointSize(page()).scaled(
        area.viewport()->size() - QSize(12, 12), Qt::KeepAspectRatio);
    auto img = render(
        pdf, page(), qMax(100, qRound(zoom * qMax(fit.width(), fit.height()))));
    sheet->setPixmap(QPixmap::fromImage(img));
    sheet->setFixedSize(img.size());
  };
  button(bar, "−", [&] {
    zoom = qMax(.5, zoom / 1.25);
    showPage();
  });
  button(bar, "Ajustar", [&] {
    zoom = 1;
    showPage();
  });
  button(bar, "+", [&] {
    zoom = qMin(6., zoom * 1.25);
    showPage();
  });
  auto hint=Dialogs::label("");
  center->addWidget(hint);
  new Dialogs::Resize(&area,&d,showPage);
  QObject::connect(&number, &QSpinBox::valueChanged, &d, [&](int n) {
    sheet->clearRegion();
    list.setCurrentRow(n - 1);
    area.verticalScrollBar()->setValue(0);
    showPage();
  });
  QObject::connect(&list, &QListWidget::currentRowChanged, &d,
                   [&](int i) { number.setValue(i + 1); });
  list.setCurrentRow(0);
  QTimer thumbs;
  QObject::connect(&thumbs, &QTimer::timeout, &d, [&] {
    int start = list.verticalScrollBar()->value() / 139;
    for (int i = start;
         i < qMin(pdf.pageCount(), start + list.height() / 139 + 2); ++i) {
      auto item = list.item(i);
      if (!item->data(Qt::UserRole).toBool()) {
        item->setData(Qt::UserRole, true);
        item->setIcon(QPixmap::fromImage(render(pdf, i, 110)));
        return;
      }
    }
  });
  thumbs.start(85);
  QTimer::singleShot(0, &d, showPage);
  auto rail=new QVBoxLayout;
  row->addLayout(rail);
  auto tabs=new QTabWidget;
  tabs->setFixedWidth(qBound(288,QFontMetrics(qApp->font()).horizontalAdvance("Extraer imágenes internas")+96,420));
  rail->addWidget(tabs,1);
  auto side=Dialogs::page(tabs,"Selección");
  QCheckBox digital("Seleccionar texto digital");
  side->addWidget(&digital);
  QImage result;
  auto current = [&] {
    auto img = render(pdf, page(), 3000, sheet->region);
    if (img.isNull())
      QMessageBox::warning(&d, "PDF", "No se pudo procesar la página.");
    return img;
  };
  auto editImage = button(side, "Enviar al editor", [&] {
    result = current();
    if (!result.isNull())
      d.accept();
  });
  editImage->setObjectName("primary");
  auto copyImage = button(side, "Copiar imagen", [&] {
    auto img = current();
    if (!img.isNull())
      qApp->clipboard()->setImage(img);
  });
  auto recognize = button(side, "Reconocer zona o página", [&] {
    auto img = current();
    if (!img.isNull())
      TextTools::recognize(&d, cfg, img);
  });
  auto digitalText = [&] {
    QString value = sheet->selected;
    if (value.trimmed().isEmpty())
      QMessageBox::information(
          &d, "Texto digital",
          "Arrastra sobre las palabras de principio a fin. Si la página es una "
          "imagen, desactiva la selección de texto y usa OCR.");
    return value;
  };
  auto copyText = button(side, "Copiar texto · Ctrl+C", [&] {
    auto t = digitalText();
    if (!t.trimmed().isEmpty())
      qApp->clipboard()->setText(t);
  });
  auto reviewText = button(side, "Revisar selección", [&] {
    auto t = digitalText();
    if (!t.trimmed().isEmpty())
      TextTools::review(&d, t, "Texto PDF");
  });
  auto switchMode = [&](bool on) {
    sheet->clearRegion();
    sheet->textMode = on;
    hint->setText(on?"Arrastra sobre las palabras para seleccionar texto digital.":"Arrastra para recortar una zona. Sin selección se usa la página completa.");
    sheet->setCursor(on ? Qt::IBeamCursor : Qt::CrossCursor);
    for (auto button : {editImage, copyImage, recognize})
      button->setVisible(!on);
    copyText->setVisible(on);
    reviewText->setVisible(on);
  };
  QObject::connect(&digital, &QCheckBox::toggled, &d, switchMode);
  switchMode(false);
  QObject::connect(new QShortcut(QKeySequence::Copy, &d), &QShortcut::activated,
                   &d, [&] {
                     if (sheet->textMode)
                       copyText->click();
                     else
                       copyImage->click();
                   });
  button(side, "Quitar selección", [&] { sheet->clearRegion(); });
  side->addStretch();
  side=Dialogs::page(tabs,"Páginas");
  side->addWidget(Dialogs::label("Intervalo de páginas","subhead"));
  QLineEdit range(
      pdf.pageCount() == 1 ? "1" : "1-" + QString::number(pdf.pageCount()));
  range.setPlaceholderText("Ej. 1-3, 5");
  range.setMaxLength(512);
  range.setAccessibleName("Intervalo de páginas");
  side->addWidget(&range);
  side->addWidget(Dialogs::label("Ejemplo: 1-3, 5"));
  button(side, "Solo página actual",
         [&] { range.setText(QString::number(number.value())); });
  QComboBox mode;
  mode.addItems({"Automático", "Texto digital",
                 "Forzar OCR", "Mantener columnas"});
  side->addWidget(Dialogs::label("Lectura de texto","subhead"));
  side->addWidget(&mode);
  mode.setToolTip("Automático usa el texto digital y recurre al OCR en las páginas sin texto.");
  auto interval = [&] {
    auto ids = pages(range.text(), pdf.pageCount());
    if (ids.isEmpty())
      QMessageBox::warning(&d, "Páginas",
                           "Indica páginas válidas, por ejemplo 1-3, 5.");
    return ids;
  };
  auto process = [&](int operation) {
    auto ids = interval();
    if (ids.isEmpty())
      return;
    QString dest, language;
    QStringList texts;
    std::unique_ptr<QTemporaryDir> batch;
    if (operation) {
      auto base = QFileDialog::getExistingDirectory(&d, "Carpeta de destino");
      if (base.isEmpty())
        return;
      batch=std::make_unique<QTemporaryDir>(base+"/DOCapture-XXXXXX");
      if (!batch->isValid()) {
        QMessageBox::warning(&d, "PDF",
                             "No se puede crear la carpeta de salida.");
        return;
      }
      dest=batch->path();
    }
    QProgressDialog task("Procesando páginas…", "Cancelar", 0, ids.size(), &d);
    task.setWindowModality(Qt::WindowModal);
    task.setAutoClose(false);
    task.setMinimumDuration(0);
    int done = 0;
    for (int i : ids) {
      task.setLabelText(QString("Página %1 · %2 de %3")
                            .arg(i + 1)
                            .arg(done + 1)
                            .arg(ids.size()));
      task.setValue(done);
      qApp->processEvents();
      if (task.wasCanceled())
        return;
      QString n = QString::number(i + 1),
              prefix =
                  dest + QString("/pagina-%1").arg(i + 1, 4, 10, QChar('0'));
      QByteArray bytes;
      if (operation == 1) {
        QSaveFile file(prefix + ".png");
        if (!file.open(QIODevice::WriteOnly) ||
            !render(pdf, i, 3000).save(&file, "PNG") || !file.commit()) {
          QMessageBox::warning(&task, "PDF", "Error al guardar la página " + n);
          return;
        }
      } else if (operation == 2) {
        if (!TextTools::run(&task, cfg, "pdfimages",
                            {"-f", n, "-l", n, "-png", path, prefix}, {}, bytes,
                            "Extrayendo imágenes…"))
          return;
      } else {
        QString value;
        if (mode.currentIndex() == 3) {
          if (!TextTools::run(&task, cfg, "pdftotext",
                              {"-layout", "-f", n, "-l", n, "-enc", "UTF-8",
                               "-nopgbrk", path, "-"},
                              {}, bytes, "Leyendo columnas…"))
            return;
          value = QString::fromUtf8(bytes);
        } else {
          if (mode.currentIndex() != 2)
            value = pdf.getAllText(i).text();
          if (mode.currentIndex() != 1 && value.trimmed().isEmpty()) {
            if (language.isEmpty()) {
              if (!TextTools::run(&task, cfg, "tesseract", {"--list-langs"}, {},
                                  bytes, "Buscando idiomas…"))
                return;
              auto langs = TextTools::languages(QString::fromUtf8(bytes));
              if (langs.isEmpty()) {
                QMessageBox::warning(&task, "OCR",
                                     "Faltan idiomas de Tesseract.");
                return;
              }
              language = QInputDialog::getItem(
                  &task, "OCR", "Idioma para las páginas escaneadas", langs,
                  qMax(0, int(langs.indexOf(
                              cfg.value("text/lang", "spa").toString()))),
                  false);
              if (language.isEmpty())
                return;
              cfg.setValue("text/lang", language);
            }
            QByteArray png;
            QBuffer buf(&png);
            buf.open(QIODevice::WriteOnly);
            if (!render(pdf, i, 3000).save(&buf, "PNG")) {
              QMessageBox::warning(&task, "PDF",
                                   "Error al leer la página " + n);
              return;
            }
            if (!TextTools::run(
                    &task, cfg, "tesseract",
                    {"stdin", "stdout", "-l", language, "--psm", "3"}, png,
                    bytes, "OCR · Página " + n))
              return;
            value = QString::fromUtf8(bytes);
          }
        }
        texts << value;
      }
      ++done;
    }
    task.hide();
    if (task.wasCanceled())
      return;
    if (operation){
      batch->setAutoRemove(false);
      QMessageBox::information(
          &d, "PDF",
          QString("Archivos guardados: %1\n%2")
              .arg(QDir(dest).entryList(QDir::Files).size())
              .arg(dest));
    } else
      TextTools::review(&d, texts.join('\f'),
                        QFileInfo(path).fileName() + " · " + range.text());
  };
  button(side, "Extraer y revisar texto", [&] { process(0); });
  button(side, "Guardar PDF buscable", [&] {
    auto ids = interval();
    if (ids.isEmpty())
      return;
    if (QMessageBox::question(
            &d, "Copia con OCR",
            "Se convertirán las páginas elegidas en imágenes y se reconocerá "
            "de nuevo el texto. La copia no conservará enlaces, formularios ni "
            "firmas. ¿Continuar?") != QMessageBox::Yes)
      return;
    TextTools::searchable(&d, cfg, path, ids.size(),
                          [&](int i) { return render(pdf, ids[i], 3000); });
  });
  button(side, "Exportar páginas PNG", [&] { process(1); });
  button(side, "Extraer imágenes internas", [&] { process(2); });
  side->addStretch();
  button(rail, "Cerrar", [&] { d.reject(); });
  d.exec();
  return result;
}
} // namespace PdfView
