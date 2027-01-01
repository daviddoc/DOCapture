#include "deskew.h"
#include "lenstable.h"
#include "theme.h"
#include <QtTest>
using namespace OcrLens;
#define CHECK(x) do{if(!(x)){qCritical()<<__LINE__<<#x;return 1;}}while(false)
int main(int argc,char **argv){
  QApplication app(argc,argv);
  Theme::apply(0);
  QList<Word> titled{{{0,0,290,15},"Resumen","p","l",95},{{0,30,45,15},"Ana","p","l",95},
    {{230,30,40,15},"10","p","l",95},{{0,60,45,15},"Luis","p","l",95},{{230,60,40,15},"9","p","l",95}};
  Grid expected{{"Resumen",""},{"Ana","10"},{"Luis","9"}};
  CHECK(grid(titled,{{0},{1,2},{3,4}},1.15)==expected);
  CHECK(grid(titled,{{0},{1,2}},1.15).first().size()==1);
  CHECK(serialize(Grid{{"voz\nequipo\tA"}},Format::CSV)=="\"voz\nequipo\tA\"");
  CHECK(serialize(Grid{{"voz\nequipo\tA"}},Format::TSV)=="voz equipo A");
  bool preview=app.arguments().contains("--preview");
  Grid example{{"Curso","Horas","Aula"},{"Robótica","12","A"},{"Lectura","","B"},{"Radio","15","C"}};
  QImage bg(820,330,QImage::Format_RGB32);bg.fill(Qt::white);
  QPainter p(&bg);
  QFont font("DejaVu Sans");font.setPixelSize(30);
  p.setFont(font);p.setPen(QColor("#213047"));
  QByteArray tsv;
  Rows rows;
  int i=0;
  for(int y=0;y<example.size();++y){
    rows.append(QList<int>{});
    for(int x=0;x<3;++x){
      auto cell=example[y][x];if(cell.isEmpty())continue;
      int left=60+260*x,top=37+65*y;
      p.drawText(left,top+28,cell);
      tsv+=QString("5\t1\t1\t1\t%1\t%2\t%3\t%4\t%5\t32\t93\t%6\n")
        .arg(y+1).arg(x+1).arg(left).arg(top).arg(p.fontMetrics().horizontalAdvance(cell)).arg(cell).toUtf8();
      rows.last()<<i++;
    }
  }
  p.end();
  if(app.arguments().contains("--tesseract")){
    QTemporaryDir input;
    CHECK(input.isValid() && bg.save(input.filePath("table.png")));
    QProcess engine;
    engine.start("tesseract",{input.filePath("table.png"),"stdout","-l","spa","--psm","6","tsv"});
    CHECK(engine.waitForFinished(25000) && engine.exitCode()==0);
    tsv=engine.readAllStandardOutput();
  }
  auto words=parse(tsv,bg.size());
  CHECK(words.size()==11 && grid(words,rows,1.15)==example);
  auto groups=reading(words,rows);
  CHECK(groups.size()==3 && groups[1].size()==3);
  CHECK(serialize(example,Format::TSV).contains("Lectura\t\tB"));
  CHECK(serialize(example,Format::Markdown).contains("| Lectura |  | B |"));
  CHECK(serialize(Grid{{"a|b"}},Format::Markdown,false).contains("a\\|b"));
  CHECK(serialize(Grid{{"a,\"b","=1+1","-3"}},Format::CSV)=="\"a,\"\"b\",\"'=1+1\",\"-3\"");
  QImage document(1100,600,QImage::Format_RGB32);document.fill(Qt::white);
  QPainter text(&document);text.setFont(font);
  for(int row=0;row<10;++row)text.drawText(50,60+50*row,"Materials for teachers and students in primary school");
  text.end();
  CHECK(correction(document)==0);
  for(double angle:{-4.,2.7}){
    auto tilted=straighten(document,angle);
    double fix=correction(tilted);
    qInfo()<<angle<<fix;
    CHECK(qAbs(fix+angle)<.35);
    CHECK(!straighten(tilted,fix).isNull());
  }
  if(preview){bg.save("lens-example.png");straighten(document,2.7).save("tilt.png");}
  QTemporaryDir tmp;
  QSettings cfg(tmp.filePath("lens.ini"),QSettings::IniFormat);
  QWidget owner;
  bool selectionOK=false,tableOK=false;
  QTimer::singleShot(100,&owner,[&]{
    auto d=qobject_cast<QDialog*>(app.activeModalWidget());if(!d)return;
    auto close=qScopeGuard([&]{d->reject();});
    auto unit=d->findChild<QComboBox*>("lensUnit");
    auto order=d->findChild<QComboBox*>("lensOrder");
    auto view=d->findChild<QGraphicsView*>();
    auto result=d->findChild<QPlainTextEdit*>();
    if(!view||!result||!unit||!order)return;
    auto scale=view->transform().m11();
    QTest::keyClick(d,Qt::Key_Minus,Qt::ControlModifier);
    QTest::qWait(160);
    if(view->transform().m11()>=scale)return;
    QTest::keyClick(d,Qt::Key_0,Qt::ControlModifier);
    QTest::qWait(160);
    if(qAbs(view->transform().m11()-scale)>.01)return;
    auto click=[&](int n){
      unit->setCurrentIndex(n);
      QTest::mouseClick(view->viewport(),Qt::LeftButton,{},view->mapFromScene(QPointF(90,49)));
      return result->toPlainText();
    };
    if(click(0)!="Curso"||click(1)!="Curso")return;
    for(int n:{2,3,4})if(click(n)!="Curso\nRobótica\nLectura\nRadio")return;
    if(preview)d->grab().save("lens-columns.png");
    for(auto button:d->findChildren<QPushButton*>())if(button->text()=="Todo")button->click();
    if(!result->toPlainText().startsWith("Curso\nRobótica\nLectura\nRadio\n\nHoras"))return;
    order->setCurrentIndex(1);
    if(!result->toPlainText().startsWith("Curso Horas Aula\nRobótica 12 A"))return;
    selectionOK=true;
    QTimer::singleShot(80,&owner,[&]{
      auto t=qobject_cast<QDialog*>(app.activeModalWidget());if(!t)return;
      auto exit=qScopeGuard([&]{t->reject();});
      auto gridView=t->findChild<QTableWidget*>();
      if(!gridView || gridView->rowCount()!=4 || gridView->columnCount()!=3)return;
      if(preview)t->grab().save("lens-table.png");
      gridView->item(2,1)->setText("10");
      QTimer::singleShot(0,t,[&app]{
        if(auto warning=qobject_cast<QMessageBox*>(app.activeModalWidget()))
          if(auto discard=warning->button(QMessageBox::Discard))discard->click();
      });
      for(auto b:t->findChildren<QPushButton*>())if(b->text()=="Copiar para Excel")b->click();
      tableOK=app.clipboard()->text().contains("Lectura\t10\tB");
    });
    d->findChild<QPushButton*>("lensTable")->click();
  });
  show(&owner,bg,tsv,cfg);
  CHECK(selectionOK && tableOK);
  qInfo()<<"Lens layout OK";
}
