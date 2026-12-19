// Adaptador de prueba. Compila el Editor real sin arrancar el servicio de instancia única.
#define main docapture_entry
#include "main.cpp"
#undef main
#include <QtTest>
#include <random>
#include <iostream>

int main(int argc,char **argv){
  QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
  QApplication app(argc,argv);
  if(app.platformName()!="offscreen")return 2;
  app.setQuitOnLastWindowClosed(false);
  QTemporaryDir dir;if(!dir.isValid())return 3;
  Editor w(true);w.show();app.processEvents();
  Canvas *c=w.findChild<Canvas*>();if(!c)return 4;
  QString path=dir.filePath("normal.docap");
  QTimer driver;
  QObject::connect(&driver,&QTimer::timeout,[&]{
    if(auto question=qobject_cast<QMessageBox*>(app.activeModalWidget())){
      if(question->windowTitle()=="Recuperar proyecto")question->button(QMessageBox::Yes)->click();
      else question->reject();
      return;
    }
    auto d=qobject_cast<QFileDialog*>(app.activeModalWidget());if(!d)return;
    d->setDirectory(dir.path());
    auto line=d->findChild<QLineEdit*>("fileNameEdit");if(!line)return;
    line->setText(QFileInfo(path).fileName());
    QMetaObject::invokeMethod(d,"accept",Qt::QueuedConnection);
  });
  driver.start(100);
  auto action=[&](QString name){
    for(auto a:w.findChildren<QAction*>())if(a->text()==name){a->trigger();return;}
    std::cerr<<"Acción ausente "<<name.toStdString()<<std::endl;
    std::exit(5);
  };
  auto open=[&]{
    for(auto b:w.findChildren<QPushButton*>())if(b->text()=="Abrir"){b->click();return;}
    std::exit(6);
  };
  QImage bg(400,200,QImage::Format_RGB32);bg.fill(Qt::red);
  c->load({bg,{{Box,{20,20},{90,90},Qt::green,3}}});c->select(0);
  action("Guardar proyecto…");
  if(!QFileInfo::exists(path)){qWarning()<<w.statusBar()->currentMessage()<<QDir(dir.path()).entryList();return 7;}
  auto orig=c->project();c->nudge({5,5});c->undo();
  std::cout<<"REVISION | mismos bytes="<<(orig==c->project())<<" título="<<w.windowTitle().toStdString()<<std::endl;
  path=dir.filePath("segunda.docap");action("Guardar proyecto…");
  c->use(Box);app.processEvents();
  QTest::mousePress(c,Qt::LeftButton,{},c->rect().center());
  QImage blue=bg;blue.fill(Qt::blue);app.clipboard()->setImage(blue);
  action("Pegar imagen");QTest::mouseRelease(c,Qt::LeftButton,{},c->rect().center());
  std::cout<<"PEGAR | se pegó azul, queda "<<c->doc().image.pixelColor(0,0).name().toStdString()<<std::endl;
  if(!app.arguments().contains("--large"))return 0;
  path=dir.filePath("grande.docap");
  QImage photo(1920,1080,QImage::Format_RGB32);std::mt19937 rng(31);
  for(int y=0;y<photo.height();y++){auto line=(QRgb*)photo.scanLine(y);for(int x=0;x<photo.width();x++)line[x]=rng()|0xff000000;}
  c->load({bg,{}});c->insertImage(photo,0,0);for(int i=1;i<33;++i)c->duplicate();
  action("Guardar proyecto…");
  std::cout<<"ESCRITURA | bytes="<<QFileInfo(path).size()<<" | "<<w.statusBar()->currentMessage().replace(dir.path(),"TEMP").toStdString()<<std::endl;
  auto originalRev=c->doc().revision;
  open();
  if(c->doc().revision==originalRev || c->doc().marks.size()!=33)return 10;
  auto data=QJsonDocument::fromJson(c->project()).object();
  auto rows=data.take("marks").toArray();
  data.remove("orderedLayers");data["version"]=5;
  QByteArray image=rows[0].toArray()[10].toString().toLatin1();
  QByteArray head=QJsonDocument(data).toJson(QJsonDocument::Compact);head.chop(1);
  path=dir.filePath("legacy.docap");
  QFile legacy(path);
  if(!legacy.open(QIODevice::WriteOnly))return 11;
  legacy.write(head+",\"marks\":[");
  int i=0;
  for(auto item:rows){
    auto r=item.toArray();r[10]=QString::fromLatin1(image);
    if(i++)legacy.write(",");
    legacy.write(QJsonDocument(r).toJson(QJsonDocument::Compact));
  }
  legacy.write("]}");legacy.close();
  auto rev=c->doc().revision;
  open();
  auto reopened=c->doc().revision!=rev && c->doc().marks.size()==33;
  std::cout<<"ANTIGUO | bytes="<<legacy.size()<<" reabierto="<<reopened<<" compacto="<<c->project().size()<<std::endl;
  if(!reopened)return 12;
  std::cout<<"REAPERTURA | "<<w.statusBar()->currentMessage().toStdString()<<std::endl;
}
