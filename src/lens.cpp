#include "lenstable.h"
#include "actionbar.h"
#include "lens.h"
#include "texttools.h"
#include <algorithm>
#include <utility>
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
// The OCR stream may interleave adjacent icons. Reconstruct only the visual
// rows inside this box, independently of paragraph and line IDs.
static QList<QList<int>> visualRows(const QList<Word> &words, QRectF box,
                                    const QSet<int> &used) {
  QList<int> ids;
  for (int i = 0; i < words.size(); ++i)
    if (!used.contains(i) && box.contains(QRectF(words[i].rect).center()))
      ids << i;
  auto center = [&](int i) { return QRectF(words[i].rect).center().y(); };
  std::stable_sort(ids.begin(), ids.end(), [&](int a, int b) {
    return center(a) < center(b);
  });
  QList<QList<int>> rows;
  for (int i : ids) {
    if (!rows.empty()) {
      const auto &row = rows.last();
      // Compare with a representative word rather than chaining through
      // tall glyphs that might connect two consecutive lines.
      int ref = row[row.size() / 2];
      if (center(i) - center(ref) <=
          .5 * qMax(words[ref].rect.height(), words[i].rect.height())) {
        rows.last() << i;
        continue;
      }
    }
    rows.append(QList<int>{i});
  }
  for (auto &row : rows)
    std::stable_sort(row.begin(), row.end(), [&](int a, int b) {
      return words[a].rect.left() < words[b].rect.left();
    });
  return rows;
}

class View : public QGraphicsView {
  struct Block {
    QRectF box;
    QList<QList<int>> rows;
  };
  QList<Block> blocks;
  QSet<int> used, selected;
  QPoint press;
  QPointF origin;
  bool dragging = false, drawingBox = false;
  int anchor = -1;
  int hit(QPoint pt) const {
    auto p = mapToScene(pt);
    for (int i = 0; i < words.size(); ++i)
      if (QRectF(words[i].rect).contains(p))
        return i;
    return -1;
  }
  void notify() {
    viewport()->update();
    changed();
  }
  void trackBox(QPoint pt) {
    auto &block = blocks.last();
    if ((press - pt).manhattanLength() < QApplication::startDragDistance()) {
      int i = hit(press);
      block.box = {};
      block.rows.clear();
      if(i>=0 && !used.contains(i)){
        if(unit==0)block.rows.append(QList<int>{i});
        else{
          const auto &word=words[i];
          // A paragraph ID is page/block/paragraph. Restrict expansion
          // to the clicked visual column if the engine merged two columns.
          for(const auto &column:layout){
            bool contains=false;
            for(const auto &row:column)if(row.contains(i)){contains=true;break;}
            if(!contains)continue;
            for(const auto &row:column){
              QList<int> ids;
              for(int id:row){
                if(used.contains(id))continue;
                if((unit==1 && row.contains(i)) ||
                   (unit==2 && words[id].paragraph==word.paragraph) ||
                   (unit==3 && words[id].paragraph.section('/',0,1)==word.paragraph.section('/',0,1)) ||
                   unit==4)ids<<id;
              }
              if(!ids.isEmpty())block.rows<<ids;
            }
            break;
          }
        }
      }
    } else {
      block.box = QRectF(origin, mapToScene(pt)).normalized().intersected(sceneRect());
      block.rows = visualRows(words, block.box, used);
    }
    selected = used;
    for (const auto &row : std::as_const(block.rows))
      for (int i : row)
        selected.insert(i);
    notify();
  }
  void mousePressEvent(QMouseEvent *e) override {
    if (e->button() != Qt::LeftButton)
      return;
    dragging = true;
    drawingBox = rectangular || e->modifiers().testFlag(Qt::ShiftModifier);
    if (drawingBox) {
      if (!(e->modifiers() & Qt::ControlModifier) || blocks.empty()) {
        blocks.clear();
        selected.clear();
      }
      first = last = anchor = -1;
      used = selected;
      blocks.append(Block{});
      press = e->pos();
      origin = mapToScene(press);
      trackBox(press);
    } else {
      anchor = hit(e->pos());
      select(anchor, anchor);
    }
  }
  void mouseMoveEvent(QMouseEvent *e) override {
    if (dragging && drawingBox) {
      trackBox(e->pos());
      return;
    }
    bool cross = rectangular || e->modifiers().testFlag(Qt::ShiftModifier);
    int i = cross && !dragging ? -1 : hit(e->pos());
    viewport()->setCursor(cross ? Qt::CrossCursor :
                          i < 0 ? Qt::ArrowCursor : Qt::IBeamCursor);
    if (dragging && anchor >= 0 && i >= 0 && i != last)
      select(anchor, i);
  }
  void mouseReleaseEvent(QMouseEvent *e) override {
    if (e->button() != Qt::LeftButton || !dragging)
      return;
    dragging = false;
    if (drawingBox) {
      trackBox(e->pos());
      if (blocks.last().rows.isEmpty()) {
        blocks.removeLast();
        notify();
      }
      used.clear();
    } else {
      int i = hit(e->pos());
      if (anchor >= 0 && i >= 0)
        select(anchor, i);
    }
  }
  void mouseDoubleClickEvent(QMouseEvent *e) override {
    if (rectangular || e->modifiers().testFlag(Qt::ShiftModifier)) {
      mousePressEvent(e);
      return;
    }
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
      if (selected.contains(i))
        p->fillRect(w.rect, QColor(96, 165, 250, 105));
      else if (marks) {
        p->setPen(
            QPen(w.confidence < 65 ? QColor("#e57621") : QColor("#2563eb"), 0));
        p->drawLine(w.rect.bottomLeft(), w.rect.bottomRight());
      }
    }
    QPen border(QColor("#409aff"), 1.5);
    border.setCosmetic(true);
    p->setPen(border);
    p->setBrush(QColor(64, 154, 255, 18));
    for (const auto &block : blocks)
      if (!block.box.isEmpty())
        p->drawRect(block.box);
  }

public:
  const QList<Word> &words;
  int first = -1, last = -1;
  bool marks = true, rectangular = true;
  int unit=0,order=0;
  Rows visual;
  QList<Rows> layout;
  Rows tableRows() const {
    if(selected.isEmpty() || selected.size()==words.size())return visual;
    Rows rows;
    for(const auto &row:visual){
      QList<int> cells;
      for(int id:row)if(selected.contains(id))cells<<id;
      if(!cells.isEmpty())rows<<cells;
    }
    return rows;
  }
  void all(){
    if(!rectangular){select(0,words.size()-1);return;}
    first=last=anchor=-1;
    blocks.clear();used.clear();selected.clear();
    blocks.append(Block{{},visual});
    for(int i=0;i<words.size();++i)selected.insert(i);
    notify();
  }
  std::function<void()> changed;
  View(QGraphicsScene *scene, const QList<Word> &items)
      : QGraphicsView(scene), words(items) {
    visual=visualRows(words,scene->sceneRect(),{});
    layout=reading(words,visual);
    setMouseTracking(true);
    setRenderHint(QPainter::SmoothPixmapTransform);
    setAlignment(Qt::AlignCenter);
    setBackgroundBrush(QColor("#10161e"));
  }
  int count() const { return selected.size(); }
  QString text(bool join) const {
    if (first >= 0)
      return selection(words, first, last);
    QStringList result;
    for (const auto &block : blocks) {
      if(order==2){
        QList<int> ids;
        for(const auto &row:block.rows)ids+=row;
        std::sort(ids.begin(),ids.end());
        QList<Word> original;
        for(int id:ids)original<<words.at(id);
        auto part=selection(original,0,original.size()-1);
        if(!part.isEmpty())result<<part;
        continue;
      }
      auto groups=order==0?reading(words,block.rows):QList<Rows>{block.rows};
      for(const auto &group:groups){
        QStringList lines;
        for (const auto &row : group) {
          QStringList parts;
          for (int i : row)
            parts << words[i].text;
          lines << parts.join(' ');
        }
        if (!lines.empty())
          result << lines.join(join ? " " : "\n");
      }
    }
    return result.join(join ? "\n" : "\n\n");
  }
  void select(int a, int b) {
    if (drawingBox) dragging = false;
    blocks.clear();
    used.clear();
    selected.clear();
    first = a;
    last = b;
    if (a >= 0 && b >= 0)
      for (int i = qMin(a,b); i <= qMax(a,b); ++i)
        selected.insert(i);
    notify();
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
void show(QWidget *owner, const QImage &image, const QByteArray &data,
          QSettings &cfg) {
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
  auto tools = new ActionBar;
  root->addLayout(tools);
  auto add = [&](QHBoxLayout *layout, QString text, auto fn) {
    auto b = new QPushButton(text);
    b->setAutoDefault(false);b->setMinimumHeight(38);
    layout->addWidget(b);
    QObject::connect(b, &QPushButton::clicked, &d, fn);
    return b;
  };
  QGraphicsScene scene;
  scene.addPixmap(QPixmap::fromImage(image));
  View view(&scene, words);
  auto fit = [&] { view.fitInView(scene.sceneRect(), Qt::KeepAspectRatio); };
  auto mode = new QButtonGroup(&d);
  auto box = new QPushButton("Rectángulo");
  auto linear = new QPushButton("Texto");
  for (auto button : {box, linear}) {
    tools->addWidget(button);
    button->setAutoDefault(false);button->setMinimumHeight(38);
    button->setCheckable(true);
    mode->addButton(button);
  }
  box->setToolTip("Arrastra un rectángulo para extraer el texto de una zona.");
  linear->setToolTip("Arrastra sobre las palabras para seleccionar texto seguido.");
  box->setObjectName("boxMode");
  linear->setObjectName("textMode");
  QComboBox unit;
  unit.setObjectName("lensUnit");
  unit.setToolTip("Define cuánto texto se selecciona con un clic.");
  unit.setAccessibleName("Seleccionar al hacer clic");
  unit.addItems({"Palabra","Línea","Párrafo","Bloque","Columna"});
  unit.setCurrentIndex(qBound(0,cfg.value("lens/unit",0).toInt(),4));
  view.unit=unit.currentIndex();
  QObject::connect(&unit,&QComboBox::currentIndexChanged,&d,[&](int i){
    view.unit=i;cfg.setValue("lens/unit",i);
  });
  tools->addWidget(&unit);
  tools->addStretch();
  auto zoomOut=add(tools, "−", [&] {
    if (view.transform().m11() > .02)
      view.scale(.8, .8);
  });
  auto fitButton=add(tools, "Ajustar", fit);
  auto zoomIn=add(tools, "+", [&] {
    if (view.transform().m11() < 10)
      view.scale(1.25, 1.25);
  });
  auto zoomKey=[&](QPushButton *button,QString name,QString key){
    button->setAccessibleName(name);
    button->setToolTip(name+" · "+key);
    button->setShortcut(QKeySequence(key));
  };
  zoomKey(zoomOut,"Alejar","Ctrl+-");
  zoomKey(zoomIn,"Acercar","Ctrl++");
  zoomKey(fitButton,"Ajustar a la ventana","Ctrl+0");
  QCheckBox marks("Subrayar");
  marks.setChecked(true);
  marks.setToolTip(
      "El naranja indica una confianza de OCR inferior a 65 sobre 100.");
  tools->addWidget(&marks);
  QObject::connect(&marks, &QCheckBox::toggled, &d, [&](bool on) {
    view.marks = on;
    view.viewport()->update();
  });
  root->addWidget(&view, 1);
  auto options = new QHBoxLayout;
  root->addLayout(options);
  QLabel hint;
  hint.setMinimumWidth(90);
  hint.setWordWrap(true);
  hint.setObjectName("hint");
  root->insertWidget(root->count()-1,&hint);
  QCheckBox join("Unir líneas");
  join.setObjectName("joinLines");
  join.setChecked(cfg.value("lens/join", false).toBool());
  QComboBox order;
  order.setObjectName("lensOrder");
  order.setAccessibleName("Orden de lectura");
  order.addItems({"Por columnas","Por filas","Orden del OCR"});
  order.setCurrentIndex(qBound(0,cfg.value("lens/order",0).toInt(),2));
  view.order=order.currentIndex();
  options->addWidget(&order);

  options->addWidget(&join);
  auto line = add(options, "Línea", [&] { view.expand(false); });
  auto paragraph = add(options, "Párrafo", [&] { view.expand(true); });
  options->addStretch();
  auto all = [&] { view.all(); };
  auto table=add(options,"Tabla…",[&]{editTable(&d,words,view.tableRows());});
  table->setObjectName("lensTable");
  table->setToolTip("Revisar la selección como tabla. Sin selección se usará la imagen completa.");
  add(options, "Todo", all);
  auto clear = add(options, "Limpiar", [&] { view.select(-1, -1); });
  QPlainTextEdit preview;
  preview.setReadOnly(true);
  QObject::connect(new QShortcut(QKeySequence("F6"),&d),&QShortcut::activated,&d,[&]{
    if(preview.hasFocus())view.setFocus(Qt::ShortcutFocusReason);
    else preview.setFocus(Qt::ShortcutFocusReason);
  });
  preview.setToolTip("F6 alterna entre la imagen y el texto reconocido.");
  preview.setMaximumHeight(110);
  preview.setPlaceholderText("Selecciona palabras en la imagen o pulsa Todo. Aquí podrás revisar el texto antes de copiarlo.");
  preview.setAccessibleDescription("Selecciona un fragmento aquí para copiar solo esa parte.");
  preview.setAccessibleName("Texto seleccionado");
  root->addWidget(&preview);
  auto actions = new ActionBar;
  root->addLayout(actions);
  QLabel status;
  actions->addWidget(&status);
  actions->addStretch();
  auto copy = [&] {
    if (!view.count())
      return;
    if(preview.textCursor().hasSelection()){
      preview.copy();
      status.setText("Fragmento copiado");
    }else{
      qApp->clipboard()->setText(preview.toPlainText());
      status.setText("Texto copiado");
    }
  };
  auto review = add(actions, "Revisar texto", [&] {
    TextTools::review(&d, preview.toPlainText(), "DOCapture Lens");
  });
  auto send = add(actions, "Copiar texto", copy);
  send->setObjectName("primary");
  send->setToolTip("Copia el fragmento resaltado en la vista previa o todo el texto de la selección · Ctrl+C");
  QObject::connect(&preview,&QPlainTextEdit::copyAvailable,send,[send](bool partial){
    send->setText(partial?"Copiar fragmento":"Copiar texto");
  });
  add(actions, "Cerrar", [&] { d.accept(); });
  view.changed = [&] {
    for (auto b : {send, review, clear})
      b->setEnabled(view.count() > 0);
    bool area = view.first < 0 && (view.rectangular || view.count());
    unit.setVisible(view.rectangular);
    order.setVisible(area);
    join.setVisible(area && view.order!=2);
    line->setVisible(!area);
    paragraph->setVisible(!area);
    line->setEnabled(view.first >= 0);
    paragraph->setEnabled(view.first >= 0);
    preview.setPlainText(view.text(join.isChecked()));
    status.setText(QString("%1 de %2 palabras").arg(view.count()).arg(words.size()));
  };
  QObject::connect(&order,&QComboBox::currentIndexChanged,&d,[&](int i){
    view.order=i;cfg.setValue("lens/order",i);view.changed();
  });
  auto setMode = [&] {
    bool switched=view.rectangular!=box->isChecked();
    view.rectangular = box->isChecked();
    if(switched && view.count()==words.size())view.all();
    view.viewport()->setCursor(view.rectangular ? Qt::CrossCursor : Qt::IBeamCursor);
    hint.setText(view.rectangular
        ? "Haz clic para seleccionar la unidad elegida o arrastra un rectángulo. Ctrl añade otra zona."
        : "Arrastra entre palabras. Doble clic selecciona la línea. Mayús + arrastrar delimita una zona.");
    view.changed();
  };
  (cfg.value("lens/rectangle", true).toBool() ? box : linear)->setChecked(true);
  QObject::connect(mode, &QButtonGroup::buttonClicked, &d, [&] {
    cfg.setValue("lens/rectangle", box->isChecked());
    setMode();
  });
  QObject::connect(&join, &QCheckBox::toggled, &d, [&](bool on) {
    cfg.setValue("lens/join", on);
    view.changed();
  });
  QObject::connect(new QShortcut(QKeySequence::SelectAll, &d),
                   &QShortcut::activated, &d, all);
  QObject::connect(new QShortcut(QKeySequence::Copy, &d), &QShortcut::activated,
                   &d, copy);
  setMode();
  QTimer::singleShot(0, &d, fit);
  d.exec();
}
} // namespace OcrLens
