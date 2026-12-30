#include "paper.h"
#include "canvas.h"
#include "theme.h"
#include <QtTest>
#define CHECK(x) do{if(!(x)){qCritical()<<__LINE__<<#x;return 1;}}while(false)

// Generated sheet with known corners and a diagonal lighting gradient.
static QImage sample(QPolygonF corners){
  QImage sheet(720,960,QImage::Format_RGB32);
  QPainter p(&sheet);
  QLinearGradient shadow(0,0,660,460);
  shadow.setColorAt(0,QColor("#878989"));shadow.setColorAt(.55,QColor("#cacaca"));shadow.setColorAt(1,QColor("#f5f5f5"));
  p.fillRect(sheet.rect(),shadow);
  auto label=[&](int x,int y,int size,QString text,bool bold=false){
    QFont f("DejaVu Sans");f.setPixelSize(size);f.setBold(bold);p.setFont(f);p.drawText(x,y,text);
  };
  p.setPen(QColor("#12527a"));
  label(55,84,20,"TALLER   /   RADIO ESCOLAR",true);
  p.drawLine(55,112,660,112);
  p.setPen(QColor("#151d26"));label(55,183,45,"La primera entrevista",true);
  label(55,240,23,"Trabajad por parejas. Elegid a una persona");
  label(55,274,23,"del centro y preparad tres preguntas.");
  for(int n=0;n<3;n++){
    p.setPen(QColor("#0e4867"));
    label(55,370+156*n,27,QStringList{"01    Presentación","02    Pregunta principal","03    Despedida"}.at(n),true);
    p.setPen(QPen(QColor("#676967"),2));
    p.drawLine(55,424+156*n,660,424+156*n);
    p.drawLine(55,462+156*n,660,462+156*n);
  }
  p.setPen(QColor("#303540"));label(55,886,21,"Duración máxima     3 minutos",true);p.end();
  QImage scene(1050,1240,QImage::Format_RGB32);scene.fill(QColor("#343d49"));
  QTransform t;
  QTransform::quadToQuad(QTransform::fromScale(720,960).map(Paper::full()),corners,t);
  QPainter photo(&scene);photo.setTransform(t);photo.drawImage(0,0,sheet);photo.end();
  return scene;
}
int main(int argc,char **argv){
  QApplication app(argc,argv);Theme::apply(0);app.setQuitOnLastWindowClosed(false);
  bool preview=app.arguments().contains("--preview");
  QPolygonF corners{{165,94},{920,180},{841,1170},{60,1055}};
  auto source=sample(corners);
  auto q=Paper::detect(source);
  CHECK(Paper::valid(q));
  auto found=QTransform::fromScale(source.width(),source.height()).map(q);
  for(int i=0;i<4;i++)CHECK(QLineF(found[i],corners[i]).length()<6);
  auto bad=q;bad.swapItemsAt(1,2);
  CHECK(!Paper::valid(bad) && Paper::prepare(source,bad,{}).isNull());
  QImage blank(200,150,QImage::Format_RGB32);blank.fill(Qt::white);
  CHECK(Paper::detect(blank).isEmpty());
  Paper::Options opt;opt.mode=Paper::Original;
  CHECK(Paper::prepare(source,Paper::full(),opt)==source);
  auto raw=Paper::prepare(source,q,opt);
  opt.mode=Paper::Document;
  auto result=Paper::prepare(source,q,opt);
  CHECK(result.width()>770 && result.height()>975);
  CHECK(qGray(raw.pixel(24,28))<170 && qGray(result.pixel(24,28))>230);
  CHECK(qGray(result.pixel(24,28))>qGray(raw.pixel(24,28))+55);
  opt.trim=true;
  auto trimmed=Paper::prepare(source,q,opt);
  qInfo()<<"Dimensions"<<result.size()<<trimmed.size();
  CHECK(trimmed.width()<result.width() && trimmed.width()>result.width()*.75);
  opt.mode=Paper::Gray;
  CHECK(Paper::prepare(source,q,opt).allGray());
  opt.mode=Paper::Binary;
  auto binary=Paper::prepare(source,q,opt);
  for(int y=0;y<binary.height();y+=5)for(int x=0;x<binary.width();x+=5){
    auto pixel=binary.pixel(x,y);CHECK(pixel==qRgb(0,0,0) || pixel==qRgb(255,255,255));
  }
  std::atomic_bool canceled{true};
  CHECK(Paper::prepare(source,q,opt,&canceled).isNull());
  Canvas canvas;
  Mark arrow{Arrow,{260,370},{340,420},Qt::blue,4};
  canvas.load({source,{arrow}});
  auto before=canvas.renderImage();
  canvas.applyDocument(result);
  CHECK(canvas.doc().marks.isEmpty() && canvas.doc().image==result);
  canvas.undo();CHECK(canvas.doc().marks.size()==1 && canvas.renderImage()==before);
  canvas.undo(true);CHECK(canvas.doc().image==result);
  if(preview){source.save("paper-source.png");result.save("paper-result.png");}
  bool exported=false,keyboard=false;
  QTimer::singleShot(120,&canvas,[&]{
    auto dlg=qobject_cast<QDialog*>(app.activeModalWidget());if(!dlg)return;
    if(preview)dlg->grab().save("paper-preview.png");
    for(auto button:dlg->findChildren<QPushButton*>())if(button->text()=="Exportar copia…")button->click();
    for(auto widget:dlg->findChildren<QWidget*>())if(widget->accessibleName().startsWith("Esquinas")){
      QTest::keyClick(widget,Qt::Key_1);QTest::keyClick(widget,Qt::Key_Right,Qt::ShiftModifier);
      keyboard=true;
    }
    dlg->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
  });
  auto edited=Paper::edit(&canvas,source,false,[&](const QImage &im){exported=im==result;return true;});
  CHECK(exported && keyboard && !edited.isNull() && edited!=result);
  QTimer::singleShot(50,&canvas,[]{if(auto dlg=qobject_cast<QDialog*>(qApp->activeModalWidget()))dlg->reject();});
  CHECK(Paper::edit(&canvas,source,true,[](auto){return false;}).isNull());
  qInfo()<<"Document preparation passed"<<result.size()<<trimmed.size();
}
