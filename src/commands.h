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
  d.resize(qMin(parent->width()-40,640),qMin(parent->height()-60,455));
  QVBoxLayout layout(&d);layout.setContentsMargins(15,15,15,15);
  QLineEdit search;search.setClearButtonEnabled(true);
  search.setPlaceholderText("Busca una acción, herramienta o atajo…");
  search.setAccessibleName("Buscar comando");
  QListWidget list;list.setAccessibleName("Comandos disponibles");
  list.setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  list.setTextElideMode(Qt::ElideMiddle);list.setSpacing(2);
  layout.addWidget(&search);layout.addWidget(&list);
  auto foot=new QLabel;layout.addWidget(foot);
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
      auto line=entry.title+"     ·     "+entry.group;
      if(!entry.keys.isEmpty())line+="     "+entry.keys;
      auto row=new QListWidgetItem(line,&list);
      row->setData(Qt::UserRole,hit.second);row->setToolTip(line);
      row->setSizeHint(QSize(1,qMax(34,d.fontMetrics().height()+14)));
    }
    list.setCurrentRow(hits.isEmpty()?-1:0);
    foot->setText(hits.isEmpty()?"Sin coincidencias. Prueba otra palabra.":
       QString("%1 comandos     ·     Intro para ejecutar     ·     Esc para volver").arg(hits.size()));
  };
  QObject::connect(&search,&QLineEdit::textChanged,&d,refresh);
  for(int step:{-1,1}){
    auto key=new QShortcut(step<0?Qt::Key_Up:Qt::Key_Down,&d);
    QObject::connect(key,&QShortcut::activated,&d,[&,step]{
      if(list.count())list.setCurrentRow((list.currentRow()+list.count()+step)%list.count());
    });
  }
  QObject::connect(&search,&QLineEdit::returnPressed,&d,[&]{if(list.currentItem())d.accept();});
  QObject::connect(&list,&QListWidget::itemActivated,&d,&QDialog::accept);
  QObject::connect(&list,&QListWidget::itemClicked,&d,&QDialog::accept);
  refresh();search.setFocus();
  if(d.exec()!=QDialog::Accepted || !list.currentItem())return;
  auto picked=items.at(list.currentItem()->data(Qt::UserRole).toInt());
  recent.removeAll(picked.id());recent.prepend(picked.id());
  settings.setValue("commands/recent",recent.mid(0,8));
  picked.run();
}
}
