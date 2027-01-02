#include "chooser.h"
#include "dialogs.h"
#include "actionbar.h"
#include "texttools.h"
namespace TextTools {
void review(QWidget *owner, QString raw, QString title) {
  auto source = normalize(raw);
  if (source.endsWith('\f'))
    source.chop(1);
  if (source.trimmed().isEmpty()) {
    QMessageBox::information(owner, "Texto",
                             "No se ha encontrado texto para revisar.");
    return;
  }
  auto changes = suggest(source);
  struct ReviewDialog final : QDialog {
    using QDialog::QDialog;
    std::function<bool()> canLeave;
    void done(int result) override {
      if(!canLeave || canLeave())QDialog::done(result);
    }
  } dlg(owner);
  dlg.setWindowTitle("DOCapture · Revisar texto");
  Dialogs::size(dlg,1140,670);
  auto root = new QVBoxLayout(&dlg);
  root->setContentsMargins(16, 16, 16, 16);
  root->setSpacing(10);
  auto line = new QHBoxLayout;
  root->addLayout(line);
  auto heading = new QLabel;
  heading->setTextFormat(Qt::PlainText);
  heading->setText(title);
  heading->setToolTip(title);
  heading->setWordWrap(true);
  heading->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
  heading->setMaximumHeight(48);
  heading->setObjectName("subhead");
  line->addWidget(heading,1);
  auto status = new QLabel;
  line->addWidget(status);
  auto tools = new ActionBar;
  root->addLayout(tools);
  auto button = [&](QHBoxLayout *layout, QString text) {
    auto b = new QPushButton(text);
    b->setAutoDefault(false);
    layout->addWidget(b);
    return b;
  };
  auto all = button(tools, "Aceptar todo"),
       none = button(tools, "Rechazar todo");
  auto filter = new QComboBox;
  filter->addItems({"Todos los cambios", "Guiones", "Párrafos", "Espacios",
                    "Cabeceras y pies"});
  tools->addStretch();
  tools->addWidget(filter);
  auto switcher=new QTabBar;
  switcher->setAccessibleName("Panel de revisión");
  for(auto label:{"Original","Cambios","Propuesta"}) switcher->addTab(label);
  switcher->setCurrentIndex(2);
  root->addWidget(switcher);
  auto splitter = new QSplitter;
  root->addWidget(splitter, 1);
  auto orig = new QPlainTextEdit, proposal = new QPlainTextEdit;
  auto list = new QListWidget;
  auto pane = [&](QString label, QWidget *child) {
    auto w = new QWidget;
    auto l = new QVBoxLayout(w);
    l->setContentsMargins(2, 2, 2, 2);
    l->addWidget(new QLabel("<b>" + label + "</b>"));
    l->addWidget(child);
    splitter->addWidget(w);
  };
  pane("Original", orig);
  pane("Cambios", list);
  pane("Propuesta editable", proposal);
  splitter->setChildrenCollapsible(false);
  splitter->setHandleWidth(5);
  bool wasSmall=true;
  auto adapt=[&]{
    bool small=dlg.width()<960;
    switcher->setVisible(small);
    for(int i=0;i<3;i++)
      splitter->widget(i)->setVisible(!small || i==switcher->currentIndex());
    if(!small && wasSmall) splitter->setSizes({365,330,365});
    wasSmall=small;
  };
  new Dialogs::Resize(&dlg,&dlg,adapt);
  QObject::connect(switcher,&QTabBar::currentChanged,&dlg,adapt);
  adapt();
  for (auto t : {orig, proposal}) {
    t->setStyleSheet("QPlainTextEdit{padding:9px;font-size:15px;selection-"
                     "background-color:#1e3a5f;}");
    t->setLineWrapMode(QPlainTextEdit::WidgetWidth);
  }
  orig->setReadOnly(true);
  orig->setPlainText(QString(source).replace('\f', '\n'));
  list->setAlternatingRowColors(false);
  list->setWordWrap(true);
  list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  list->setStyleSheet(
      "QListWidget::item{border-bottom:1px solid #334052;padding:8px 4px;} "
      "QListWidget::indicator{width:13px;height:13px;border:1px solid "
      "#94a8b7;border-radius:3px;} "
      "QListWidget::indicator:checked{background:#60a5fa;border:2px solid "
      "#2563eb;} QListWidget::indicator:unchecked{background:#1b212a;}");
  const QStringList labels = {"Unir palabra", "Unir líneas", "Ajustar espacio",
                              "Retirar cabecera o pie"};
  for (const auto &c : changes) {
    int lo = qMax(0, c.start - 12),
        hi = qMin(int(source.size()), c.start + c.length + 12);
    auto left = source.mid(lo, c.start - lo),
         right = source.mid(c.start + c.length, hi - c.start - c.length);
    auto sample = source.mid(lo, hi - lo);
    sample.replace('\n', " ↵ ").replace('\f', " | ");
    auto preview = left + c.replacement + right;
    preview.replace('\n', ' ').replace('\f', ' ');
    if (c.rule == Margin) {
      sample = source.mid(c.start, c.length).trimmed();
      preview = "Retirar esta línea";
    }
    if (c.rule == Spacing)
      sample.replace(' ', QChar(0x00b7));
    auto row = new QListWidgetItem(
        labels[c.rule] + "\n" + sample + "\n→ " + preview, list);
    row->setFlags(row->flags() | Qt::ItemIsUserCheckable);
    row->setCheckState(c.enabled ? Qt::Checked : Qt::Unchecked);
    row->setToolTip(
        "Marca para aplicar o desmarca para conservar el original.");
  }
  auto guide=Dialogs::label("Marca los cambios que quieras aplicar. La propuesta se puede editar antes de copiar o guardar.");
  root->addWidget(guide);
  auto foot=new ActionBar;
  root->addLayout(foot);
  auto restore=button(foot,"Restaurar original");
  foot->addStretch();
  auto exportButton=button(foot,"Guardar");
  auto exportMenu=new QMenu(exportButton);
  auto txt=exportMenu->addAction("Texto (.txt)");
  auto md=exportMenu->addAction("Markdown (.md)");
  exportButton->setMenu(exportMenu);
  auto copy=button(foot,"Copiar propuesta"), close=button(foot,"Cerrar");
  copy->setObjectName("primary");
  auto accepted = [&]() {
    return std::count_if(changes.cbegin(), changes.cend(),
                         [](const Change &c) { return c.enabled; });
  };
  auto refresh = [&] {
    auto result = TextTools::apply(source, changes);
    proposal->setPlainText(result.replace('\f', '\n'));
    proposal->document()->setModified(false);
    status->setText((QString("%1 de %2 cambios aplicados   ·   %3 ") +
                     QString(source.contains('\f') ? "páginas" : "página"))
                        .arg(accepted())
                        .arg(changes.size())
                        .arg(1 + source.count('\f')));
  };
  auto permit = [&]() {
    return !proposal->document()->isModified() ||
           QMessageBox::question(&dlg, "Edición manual",
                                 "Al recalcular se perderán las ediciones "
                                 "manuales de la propuesta. ¿Continuar?",
                                 QMessageBox::Yes | QMessageBox::No,
                                 QMessageBox::No) == QMessageBox::Yes;
  };
  auto highlight = [&](int i) {
    if (i < 0 || i >= changes.size())
      return;
    auto c = changes.at(i);
    QTextCursor cur(orig->document());
    cur.setPosition(c.start);
    cur.setPosition(c.start + c.length, QTextCursor::KeepAnchor);
    orig->setTextCursor(cur);
    orig->centerCursor();
    if (proposal->document()->isModified())
      return;
    int pos = c.start;
    for (int j = 0; j < i; ++j)
      if (changes[j].enabled)
        pos += changes[j].replacement.size() - changes[j].length;
    QTextCursor p(proposal->document());
    p.setPosition(qMax(0, pos - 6));
    p.setPosition(
        qMin(int(proposal->document()->characterCount() - 1), pos + 6),
        QTextCursor::KeepAnchor);
    proposal->setTextCursor(p);
    proposal->centerCursor();
  };
  QObject::connect(list, &QListWidget::currentRowChanged, &dlg, highlight);
  QObject::connect(
      list, &QListWidget::itemChanged, &dlg, [&](QListWidgetItem *row) {
        int i = list->row(row);
        bool value = row->checkState() == Qt::Checked;
        if (i < 0 || i >= changes.size() || value == changes[i].enabled)
          return;
        if (!permit()) {
          QSignalBlocker block(list);
          row->setCheckState(changes[i].enabled ? Qt::Checked : Qt::Unchecked);
          return;
        }
        changes[i].enabled = value;
        refresh();
        highlight(i);
      });
  auto batch = [&](bool state, bool entire) {
    if (!permit())
      return;
    QSignalBlocker guard(list);
    for (int i = 0; i < changes.size(); ++i) {
      auto row = list->item(i);
      if (!entire && row->isHidden())
        continue;
      changes[i].enabled = state;
      row->setCheckState(state ? Qt::Checked : Qt::Unchecked);
    }
    refresh();
  };
  QObject::connect(all, &QPushButton::clicked, &dlg,
                   [&] { batch(true, false); });
  QObject::connect(none, &QPushButton::clicked, &dlg,
                   [&] { batch(false, false); });
  QObject::connect(restore, &QPushButton::clicked, &dlg,
                   [&] { batch(false, true); });
  QObject::connect(
      filter, &QComboBox::currentIndexChanged, &dlg, [&](int value) {
        for (int i = 0; i < changes.size(); ++i)
          list->item(i)->setHidden(value && value != changes[i].rule + 1);
        all->setText(value ? "Aceptar visibles" : "Aceptar todo");
        none->setText(value ? "Rechazar visibles" : "Rechazar todo");
      });
  QObject::connect(copy, &QPushButton::clicked, &dlg, [&] {
    qApp->clipboard()->setText(proposal->toPlainText());
    status->setText("Propuesta copiada al portapapeles");
  });
  QString saved;
  auto save = [&](bool markdown) -> bool {
    QString ext = markdown ? ".md" : ".txt";
    QString dest = Chooser::getSaveFileName(
        &dlg, "Guardar propuesta", "Texto" + ext,
        markdown ? "Markdown (*.md)" : "Texto (*.txt)");
    if (dest.isEmpty())
      return false;
    if (!dest.endsWith(ext, Qt::CaseInsensitive)) {
      dest += ext;
      if (QFile::exists(dest) &&
          QMessageBox::question(&dlg, "Guardar",
                                "¿Sustituir el archivo existente?") !=
              QMessageBox::Yes)
        return false;
    }
    auto text = proposal->document()->isModified()
                    ? proposal->toPlainText()
                    : TextTools::apply(source, changes);
    auto bytes = format(text, markdown).toUtf8();
    QSaveFile file(dest);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() ||
        !file.commit()){
      QMessageBox::warning(&dlg, "Guardar", "No se pudo guardar la propuesta.");
      return false;
    }
    saved=proposal->toPlainText();
    status->setText("Guardado en UTF-8");
    return true;
  };
  QObject::connect(txt, &QAction::triggered, &dlg, [&] { save(false); });
  QObject::connect(md, &QAction::triggered, &dlg, [&] { save(true); });
  QObject::connect(close, &QPushButton::clicked, &dlg, &QDialog::accept);
  refresh();
  saved=proposal->toPlainText();
  dlg.canLeave=[&]{
    if(saved==proposal->toPlainText())return true;
    auto answer=QMessageBox::question(&dlg,"Revisar texto",
        "¿Guardar la propuesta de texto antes de cerrar?",
        QMessageBox::Save|QMessageBox::Discard|QMessageBox::Cancel,QMessageBox::Save);
    return answer==QMessageBox::Discard || (answer==QMessageBox::Save && save(false));
  };
  if (changes.isEmpty()) {
    list->addItem("No se han detectado cambios. Puedes editar la propuesta "
                  "directamente.");
    all->setEnabled(false);
    none->setEnabled(false);
    filter->setEnabled(false);
    guide->setText("No hay correcciones sugeridas. Puedes editar el texto directamente.");
  }
  dlg.exec();
}
} // namespace TextTools
