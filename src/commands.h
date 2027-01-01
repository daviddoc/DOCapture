#pragma once
#include <QtWidgets>
#include <functional>
#include <algorithm>
namespace Commands {
struct Item {
  QString group,title,keys;
  std::function<void()> run;
  QString id() const {return group+"/"+title;}
};
inline QString fold(QString text){
  static const QRegularExpression accent(R"(\p{M})");
  return text.toCaseFolded().normalized(QString::NormalizationForm_D).remove(accent);
}
inline int score(const Item &item,QString query){
  const auto name=fold(item.title);
  auto full=fold(item.group+" "+item.title+" "+item.keys);
  for(auto word:fold(query).simplified().split(' ',Qt::SkipEmptyParts))
    if(!full.contains(word))return -1;
  if(query.isEmpty())return 0;
  return name.startsWith(fold(query))?2:name.contains(fold(query))?1:0;
}
inline void open(QWidget *parent,QList<Item> items,QSettings &settings){
  QDialog d(parent);
  d.setWindowTitle("Buscar comando");
  const auto screen=parent->screen()->availableGeometry().size();
  d.resize(qMin(760,qMax(340,screen.width()-48)),qMin(550,qMax(300,screen.height()-80)));
  QFont ui=d.font();
  ui.setFamilies({"Inter","Noto Sans","Segoe UI","DejaVu Sans"});
  ui.setFixedPitch(false);
  ui.setStyleHint(QFont::SansSerif);
  d.setFont(ui);
  QVBoxLayout layout(&d);layout.setContentsMargins(14,14,14,12);layout.setSpacing(10);
  QLineEdit search;search.setClearButtonEnabled(true);
  search.setPlaceholderText("Busca una acción, herramienta o atajo…");
  search.setAccessibleName("Buscar comando");
  QTreeWidget list;list.setAccessibleName("Comandos disponibles");
  list.setObjectName("commandResults");
  list.setColumnCount(3);
  list.setHeaderLabels({"Comando","Categoría","Atajo"});
  list.setRootIsDecorated(false);
  list.setIndentation(0);
  list.setUniformRowHeights(true);
  list.setAllColumnsShowFocus(true);
  list.setSelectionBehavior(QAbstractItemView::SelectRows);
  list.setSelectionMode(QAbstractItemView::SingleSelection);
  list.setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  list.setTextElideMode(Qt::ElideRight);
  list.setAlternatingRowColors(true);
  auto palette=list.palette();
  const auto base=palette.color(QPalette::Base), fg=palette.color(QPalette::Text);
  palette.setColor(QPalette::AlternateBase,QColor((base.red()*23+fg.red())/24,
          (base.green()*23+fg.green())/24,(base.blue()*23+fg.blue())/24));
  list.setPalette(palette);
  list.setStyleSheet("QTreeWidget { background:palette(base);color:palette(text);"
    "border:1px solid palette(mid);border-radius:4px; }"
    "QHeaderView::section {background:palette(window);color:palette(window-text);"
    "padding:7px 8px;border:0;border-bottom:1px solid palette(mid);font-weight:600;}"
    "QTreeWidget::item {padding:3px 8px;}"
    "QTreeWidget::item:selected {background:palette(highlight);color:palette(highlighted-text);}");
  auto header=list.header();
  header->setSectionsClickable(false);
  header->setSectionsMovable(false);
  header->setStretchLastSection(false);
  header->setMinimumSectionSize(0);
  header->setSectionResizeMode(0,QHeaderView::Stretch);
  header->setSectionResizeMode(1,QHeaderView::Fixed);
  header->setSectionResizeMode(2,QHeaderView::Fixed);
  QFontMetrics metrics(ui);
  int groupWidth=metrics.horizontalAdvance("Categoría")+24;
  for(const auto &item:items)groupWidth=qMax(groupWidth,metrics.horizontalAdvance(item.group)+24);
  header->resizeSection(1,qMin(qMax(105,groupWidth),d.width()/4));
  int keyWidth=metrics.horizontalAdvance("Atajo")+24;
  for(const auto &item:items)keyWidth=qMax(keyWidth,metrics.horizontalAdvance(item.keys)+24);
  header->resizeSection(2,qMin(qMax(76,keyWidth),d.width()/4));
  layout.addWidget(&search);layout.addWidget(&list,1);
  auto footer=new QHBoxLayout;
  auto foot=new QLabel;
  auto hint=new QLabel(d.width()>=600?"↑ ↓ Elegir   ·   Intro Ejecutar   ·   Esc Cerrar":"↑ ↓  ·  Intro  ·  Esc");
  hint->setToolTip("Flechas para elegir, Intro para ejecutar, Esc para cerrar");
  hint->setAccessibleName("Flechas para elegir, Intro para ejecutar, Esc para cerrar");
  footer->addWidget(foot,1);footer->addWidget(hint);
  layout.addLayout(footer);
  auto recent=settings.value("commands/recent").toStringList();
  auto refresh=[&]{
    QList<QPair<int,int>> hits;
    for(int i=0;i<items.size();++i){
      auto &entry=items.at(i);
      int rank=score(entry,search.text().trimmed());
      if(rank<0)continue;
      int order=recent.indexOf(entry.id());
      hits.append({rank*20+(order<0?0:10-order),i});
    }
    std::stable_sort(hits.begin(),hits.end(),[](auto a,auto b){return a.first>b.first;});
    list.clear();
    for(auto hit:hits){
      auto &entry=items.at(hit.second);
      auto row=new QTreeWidgetItem(&list,{entry.title, entry.group, entry.keys});
      row->setData(0,Qt::UserRole,hit.second);
      for(int col=0;col<3;++col){
        row->setToolTip(col,row->text(col));
        row->setSizeHint(col,QSize(1,qMax(32,metrics.height()+12)));
      }
    }
    if(!hits.isEmpty())list.setCurrentItem(list.topLevelItem(0),0);
    foot->setText(hits.isEmpty()?"Sin coincidencias":hits.size()==1?"1 comando":QString("%1 comandos").arg(hits.size()));
  };
  QObject::connect(&search,&QLineEdit::textChanged,&d,refresh);
  for(int step:{-1,1}){
    auto key=new QShortcut(step<0?Qt::Key_Up:Qt::Key_Down,&search);
    key->setContext(Qt::WidgetShortcut);
    QObject::connect(key,&QShortcut::activated,&d,[&,step]{
      const int count=list.topLevelItemCount();
      if(count){
        int current=list.indexOfTopLevelItem(list.currentItem());
        list.setCurrentItem(list.topLevelItem((current+count+step)%count),0);
        list.scrollToItem(list.currentItem());
      }
    });
  }
  QObject::connect(&search,&QLineEdit::returnPressed,&d,[&]{if(list.currentItem())d.accept();});
  QObject::connect(&list,&QTreeWidget::itemActivated,&d,&QDialog::accept);
  QObject::connect(&list,&QTreeWidget::itemClicked,&d,&QDialog::accept);
  refresh();search.setFocus();
  if(d.exec()!=QDialog::Accepted || !list.currentItem())return;
  auto picked=items.at(list.currentItem()->data(0,Qt::UserRole).toInt());
  recent.removeAll(picked.id());recent.prepend(picked.id());
  settings.setValue("commands/recent",recent.mid(0,8));
  picked.run();
}
}
