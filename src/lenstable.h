#pragma once
#include "chooser.h"
#include "lenslayout.h"

namespace OcrLens {
inline void editTable(QWidget *owner,const QList<Word> &words,const Rows &rows){
  struct TableDialog final : QDialog {
    using QDialog::QDialog;
    bool changed=false;
    void done(int result) override {
      // Commit an active cell editor before checking for unsaved changes.
      if(auto widget=focusWidget())widget->clearFocus();
      if(changed && QMessageBox::question(this,"Cerrar tabla",
          "Hay correcciones sin guardar. ¿Descartarlas y cerrar la tabla?",
          QMessageBox::Discard|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Discard)return;
      QDialog::done(result);
    }
  } d(owner);
  d.setWindowTitle("OCR · Tabla");
  d.setWindowFlag(Qt::WindowMaximizeButtonHint);
  d.resize(QSize(900,600).boundedTo(owner->screen()->availableGeometry().size()*.92));
  auto root=new QVBoxLayout(&d);
  auto bar=new QHBoxLayout;
  root->addLayout(bar);
  bar->addWidget(new QLabel("Separación"));
  QComboBox spacing;
  spacing.addItems({"Estrecha","Normal","Amplia"});spacing.setCurrentIndex(1);
  spacing.setAccessibleName("Separación mínima entre columnas");bar->addWidget(&spacing);
  bar->addStretch();
  QLabel size;bar->addWidget(&size);
  QTableWidget table;
  table.setAccessibleName("Celdas reconocidas");
  table.horizontalHeader()->setMinimumSectionSize(64);
  table.setShowGrid(true);
  table.setStyleSheet("QTableWidget { gridline-color: palette(mid); }");
  table.setSelectionMode(QAbstractItemView::ExtendedSelection);
  root->addWidget(&table,1);
  QLabel hint("Doble clic para corregir una celda. Selecciona celdas y pulsa Supr para vaciarlas.");
  hint.setWordWrap(true);root->addWidget(&hint);
  QCheckBox header("Primera fila como encabezado en Markdown");
  header.setChecked(true);root->addWidget(&header);
  auto footer=new QHBoxLayout;root->addLayout(footer);
  QPushButton copy("Copiar para Excel"),save("Guardar…"),close("Cerrar");
  copy.setObjectName("primary");
  save.setToolTip("Guarda todas las celdas. CSV conserva saltos de línea y tabulaciones.");
  copy.setToolTip("Copia toda la tabla. Los saltos y tabulaciones dentro de una celda se sustituyen por espacios.");
  for(auto b:{&copy,&save,&close}){b->setAutoDefault(false);b->setMinimumHeight(38);}
  footer->addWidget(&copy);footer->addWidget(&save);footer->addStretch();footer->addWidget(&close);
  bool &changed=d.changed;
  int current=1;
  auto rebuild=[&](int index){
    if(changed && QMessageBox::question(&d,"Volver a detectar","Se perderán las correcciones manuales. ¿Continuar?",
          QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes){
      spacing.setCurrentIndex(current);return;
    }
    const double gaps[]={.65,1.15,2.1};
    auto values=grid(words,rows,gaps[index]);
    QSignalBlocker block(&table);
    table.clear();table.setRowCount(values.size());table.setColumnCount(values.isEmpty()?0:values.first().size());
    for(int y=0;y<values.size();++y)for(int x=0;x<values.at(y).size();++x)
      table.setItem(y,x,new QTableWidgetItem(values.at(y).at(x)));
    table.horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    table.resizeColumnsToContents();
    for(int x=0;x<table.columnCount();++x)table.setColumnWidth(x,qBound(110,table.columnWidth(x)+24,450));
    if(table.columnCount() && table.horizontalHeader()->length()<d.width()-80)
      table.horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    size.setText(QString("%1 filas · %2 columnas").arg(table.rowCount()).arg(table.columnCount()));
    if(values.isEmpty())hint.setText("La tabla es demasiado grande. Selecciona una zona más pequeña o aumenta la separación.");
    else if(table.columnCount()==1)hint.setText("Solo se detectó una columna. Prueba una separación más estrecha o delimita mejor la tabla.");
    else hint.setText("Doble clic para corregir una celda. Selecciona celdas y pulsa Supr para vaciarlas.");
    current=index;changed=false;save.setEnabled(!values.isEmpty());copy.setEnabled(!values.isEmpty());
  };
  rebuild(1);
  QObject::connect(&spacing,&QComboBox::activated,&d,rebuild);
  QObject::connect(&table,&QTableWidget::cellChanged,&d,[&]{changed=true;});
  auto clear=new QShortcut(QKeySequence::Delete,&table);
  clear->setContext(Qt::WidgetShortcut);
  QObject::connect(clear,&QShortcut::activated,&d,[&]{for(auto item:table.selectedItems())item->setText({});});
  auto content=[&](Format format){
    Grid result;
    for(int y=0;y<table.rowCount();++y){
      QStringList row;
      for(int x=0;x<table.columnCount();++x)row<<table.item(y,x)->text();
      result.append(row);
    }
    return serialize(result,format,header.isChecked());
  };
  QObject::connect(&copy,&QPushButton::clicked,&d,[&]{
    qApp->clipboard()->setText(content(Format::TSV));
    hint.setText("Tabla completa copiada. Pégala en Excel o Calc con Ctrl + V.");
  });
  auto menu=new QMenu(&save);
  for(auto ext:{QString("csv"),QString("md")}){
    bool csv=ext=="csv";
    menu->addAction(csv?"CSV (UTF-8)":"Markdown",[&,csv,ext]{
      auto path=Chooser::getSaveFileName(&d,"Guardar tabla","Tabla."+ext,"Tabla (*."+ext+")");
      if(path.isEmpty())return;
      if(!path.endsWith("."+ext,Qt::CaseInsensitive)){
        path+="."+ext;
        if(QFileInfo::exists(path) && QMessageBox::question(&d,"Guardar tabla",
          "¿Reemplazar "+QFileInfo(path).fileName()+"?",QMessageBox::Yes|QMessageBox::No,
          QMessageBox::No)!=QMessageBox::Yes)return;
      }
      auto bytes=content(csv?Format::CSV:Format::Markdown).toUtf8();
      if(csv)bytes.prepend(QByteArray::fromHex("efbbbf"));
      QSaveFile file(path);
      if(!file.open(QIODevice::WriteOnly) || file.write(bytes)!=bytes.size() || !file.commit()){
        QMessageBox::warning(&d,"Guardar tabla",file.errorString());return;
      }
      changed=false;
      hint.setText("Tabla guardada en "+QFileInfo(path).fileName());
    });
  }
  save.setMenu(menu);
  QObject::connect(&close,&QPushButton::clicked,&d,&QDialog::accept);
  d.exec();
}
}
