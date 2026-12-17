#include "lens.h"
#include "texttools.h"
namespace OcrLens {
QList<Word> parse(const QByteArray &data, QSize size) {
  QList<Word> result;
  for (auto row : data.split('\n')) {
    auto f = row.split('\t');
    if (f.size() != 12 || f[0] != "5")
      continue;
    int v[10];
    bool valid = true;
    for (int k = 1; k <= 9; ++k) {
      bool ok = false;
      v[k] = f[k].toInt(&ok);
      if (!ok || v[k] < 0)
        valid = false;
    }
    bool ok = false;
    double confidence = f[10].toDouble(&ok);
    auto text = QString::fromUtf8(f[11]).trimmed();
    if (!valid || !ok || !qIsFinite(confidence) || confidence < 0 ||
        confidence > 100 || text.isEmpty() || !v[8] || !v[9] ||
        v[6] > size.width() - v[8] || v[7] > size.height() - v[9])
      continue;
    auto paragraph = QString::number(v[1]) + "/" + QString::number(v[2]) + "/" +
                     QString::number(v[3]);
    result.append(Word{QRect(v[6], v[7], v[8], v[9]), text, paragraph,
                       paragraph + "/" + QString::number(v[4]), confidence});
  }
  return result;
}
QString selection(const QList<Word> &words, int first, int last) {
  if (first > last)
    std::swap(first, last);
  if (first < 0 || last >= words.size())
    return {};
  QString text;
  for (int i = first; i <= last; ++i) {
    if (i > first) {
      auto &prior = words[i - 1];
      auto &next = words[i];
      if (next.paragraph != prior.paragraph)
        text += "\n\n";
      else if (next.line != prior.line)
        text += "\n";
      else
        text += " ";
    }
    text += words[i].text;
  }
  return text;
}
class View : public QGraphicsView {
  int anchor = -1;
  int hit(QPoint pt) const {
    auto p = mapToScene(pt);
    for (int i = 0; i < words.size(); ++i)
      if (QRectF(words[i].rect).contains(p))
        return i;
    return -1;
  }
  void mousePressEvent(QMouseEvent *e) override {
    if (e->button() != Qt::LeftButton)
      return;
    anchor = hit(e->pos());
    select(anchor, anchor);
  }
  void mouseMoveEvent(QMouseEvent *e) override {
    int i = hit(e->pos());
    viewport()->setCursor(i < 0 ? Qt::ArrowCursor : Qt::IBeamCursor);
    if (i >= 0 && anchor >= 0 && (e->buttons() & Qt::LeftButton) && i != last)
      select(anchor, i);
  }
  void mouseDoubleClickEvent(QMouseEvent *e) override {
    int i = hit(e->pos());
    if (i < 0)
      return;
    anchor = -1;
    select(i, i);
    expand(false);
  }
  void drawForeground(QPainter *p, const QRectF &visible) override {
    for (int i = 0; i < words.size(); ++i) {
      auto &w = words[i];
      if (!visible.intersects(w.rect))
        continue;
      if (i >= qMin(first, last) && i <= qMax(first, last))
        p->fillRect(w.rect, QColor(96, 165, 250, 105));
      else if (marks) {
        p->setPen(
            QPen(w.confidence < 65 ? QColor("#e57621") : QColor("#2563eb"), 0));
        p->drawLine(w.rect.bottomLeft(), w.rect.bottomRight());
      }
    }
  }

public:
  const QList<Word> &words;
  int first = -1, last = -1;
  bool marks = true;
  std::function<void()> changed;
  View(QGraphicsScene *scene, const QList<Word> &items)
      : QGraphicsView(scene), words(items) {
    setMouseTracking(true);
    setRenderHint(QPainter::SmoothPixmapTransform);
    setAlignment(Qt::AlignCenter);
    setBackgroundBrush(QColor("#10161e"));
  }
  void select(int a, int b) {
    first = a;
    last = b;
    viewport()->update();
    changed();
  }
  void expand(bool paragraph) {
    if (first < 0)
      return;
    int a = qMin(first, last), b = qMax(first, last);
    auto same = [&](int i, int j) {
      return paragraph ? words[i].paragraph == words[j].paragraph
                       : words[i].line == words[j].line;
    };
    while (a > 0 && same(a - 1, a))
      --a;
    while (b + 1 < words.size() && same(b, b + 1))
      ++b;
    select(a, b);
  }
};
void show(QWidget *owner, const QImage &image, const QByteArray &data) {
  auto words = parse(data, image.size());
  if (words.isEmpty()) {
    QMessageBox::information(
        owner, "DOCapture Lens",
        "No se detectaron palabras. Prueba otro idioma, giro o distribución.");
    return;
  }
  QDialog d(owner);
  d.setWindowTitle("DOCapture Lens · Selección de texto");
  d.setWindowFlag(Qt::WindowMaximizeButtonHint);
  d.resize(QSize(1100, 760).boundedTo(
      owner->screen()->availableGeometry().size() * .93));
  auto root = new QVBoxLayout(&d);
  auto tools = new QHBoxLayout;
  root->addLayout(tools);
  auto add = [&](QHBoxLayout *layout, QString text, auto fn) {
    auto b = new QPushButton(text);
    b->setAutoDefault(false);
    layout->addWidget(b);
    QObject::connect(b, &QPushButton::clicked, &d, fn);
    return b;
  };
  QGraphicsScene scene;
  scene.addPixmap(QPixmap::fromImage(image));
  View view(&scene, words);
  auto fit = [&] { view.fitInView(scene.sceneRect(), Qt::KeepAspectRatio); };
  add(tools, "−", [&] {
    if (view.transform().m11() > .02)
      view.scale(.8, .8);
  });
  add(tools, "Ajustar", fit);
  add(tools, "+", [&] {
    if (view.transform().m11() < 10)
      view.scale(1.25, 1.25);
  });
  QCheckBox marks("Subrayar palabras");
  marks.setChecked(true);
  marks.setToolTip(
      "El naranja indica una confianza de OCR inferior a 65 sobre 100.");
  tools->addWidget(&marks);
  QObject::connect(&marks, &QCheckBox::toggled, &d, [&](bool on) {
    view.marks = on;
    view.viewport()->update();
  });
  tools->addStretch();
  auto line = add(tools, "Línea", [&] { view.expand(false); });
  auto paragraph = add(tools, "Párrafo", [&] { view.expand(true); });
  auto all = [&] { view.select(0, words.size() - 1); };
  add(tools, "Todo", all);
  root->addWidget(&view, 1);
  root->addWidget(new QLabel("Pulsa una palabra o arrastra entre dos palabras. "
                             "Doble clic para seleccionar una línea."));
  QPlainTextEdit preview;
  preview.setReadOnly(true);
  preview.setMaximumHeight(110);
  preview.setPlaceholderText("Aquí aparecerá la selección.");
  preview.setAccessibleName("Texto seleccionado");
  root->addWidget(&preview);
  auto actions = new QHBoxLayout;
  root->addLayout(actions);
  QLabel status;
  actions->addWidget(&status);
  actions->addStretch();
  auto copy = [&] {
    if (view.first < 0)
      return;
    qApp->clipboard()->setText(preview.toPlainText());
    status.setText("Texto copiado");
  };
  auto review = add(actions, "Revisar texto", [&] {
    TextTools::review(&d, preview.toPlainText(), "DOCapture Lens");
  });
  auto send = add(actions, "Copiar texto", copy);
  send->setObjectName("primary");
  add(actions, "Cerrar", [&] { d.accept(); });
  view.changed = [&] {
    bool active = view.first >= 0;
    for (auto b : {line, paragraph, send, review})
      b->setEnabled(active);
    preview.setPlainText(selection(words, view.first, view.last));
    status.setText(QString("Palabras seleccionadas · %1 de %2")
                       .arg(active ? qAbs(view.last - view.first) + 1 : 0)
                       .arg(words.size()));
  };
  QObject::connect(new QShortcut(QKeySequence::SelectAll, &d),
                   &QShortcut::activated, &d, all);
  QObject::connect(new QShortcut(QKeySequence::Copy, &d), &QShortcut::activated,
                   &d, copy);
  view.changed();
  QTimer::singleShot(0, &d, fit);
  d.exec();
}
} // namespace OcrLens
