#include "canvas.h"
#include "recovery.h"
#include <QMainWindow>

class Preview final:public QMainWindow{
  Canvas *canvas=new Canvas;
  Recovery recovery{QCoreApplication::applicationDirPath()+"/recovery-svg"};
  QString path;
  QDateTime modified;
  quint64 saved=0;
  bool dirty=false;
  QTimer timer;
  void warn(QString msg){QMessageBox::warning(this,"DOCapture SVG",msg);}
  bool confirm(){
    if(!dirty)return true;
    auto r=QMessageBox::question(this,"Cambios pendientes","¿Guardar antes de continuar?",
      QMessageBox::Save|QMessageBox::Discard|QMessageBox::Cancel,QMessageBox::Save);
    return r==QMessageBox::Discard || (r==QMessageBox::Save && save(false));
  }
  void refresh(){
    dirty=canvas->doc().revision!=saved;
    setWindowTitle((dirty?QString("* "):QString())+(path.isEmpty()?"Sin título":QFileInfo(path).fileName())+
      "   ·   DOCapture SVG   ·   Vista previa");
    if(!dirty)recovery.clear();
  }
  bool save(bool copy){
    if(canvas->inGesture()||canvas->doc().image.isNull())return false;
    QString target=copy?QString():path;
    if(!target.isEmpty() && QFileInfo(target).lastModified()!=modified){
      warn("El archivo ha cambiado fuera del editor. Guarda con otro nombre.");target.clear();
    }
    if(target.isEmpty()){
      target=QFileDialog::getSaveFileName(this,"Guardar proyecto","Captura.svg","SVG (*.svg)",nullptr,QFileDialog::DontConfirmOverwrite);
      if(target.isEmpty())return false;
      if(!target.endsWith(".svg",Qt::CaseInsensitive))target+=".svg";
      if(QFile::exists(target)&&QMessageBox::question(this,"Guardar","¿Reemplazar "+target+"?",
         QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Yes)return false;
    }
    auto data=canvas->project();
    if(data.isEmpty()){warn("No se pudo validar el SVG. Se conserva el archivo anterior.");return false;}
    if(data.contains("<docap:scene") && QMessageBox::question(this,"Proyecto avanzado",
       "El SVG conserva los originales, incluso bajo las coberturas. En Inkscape se verá una imagen renderizada. Para compartir usa PNG. ¿Guardar?",
       QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Yes)return false;
    QSaveFile f(target);
    if(!f.open(QIODevice::WriteOnly)||f.write(data)!=data.size()||!f.commit()){
      warn("No se pudo guardar el archivo.");return false;
    }
    path=target;modified=QFileInfo(target).lastModified();saved=canvas->doc().revision;refresh();
    statusBar()->showMessage("Guardado en "+target,5000);return true;
  }
  void replace(Page p,QString target={}){
    recovery.clear();path=target;modified=QFileInfo(path).lastModified();
    canvas->load(std::move(p));saved=path.isEmpty()?0:canvas->doc().revision;refresh();
  }
  void open(QString name,bool recovered=false){
    if(name.isEmpty())return;
    Page p;
    bool svg=name.endsWith(".svg",Qt::CaseInsensitive);
    if(svg){
      QFile f(name);QString error="Error de lectura o SVG superior a 256 MiB.";
      if(!f.open(QIODevice::ReadOnly)||f.size()>Canvas::maxSvgBytes ||
         !Canvas::decodeSvg(f.read(Canvas::maxSvgBytes+1),p,error)){
        warn(error.isEmpty()?"SVG de DOCapture incompatible.":error);return;
      }
    }else{
      QImageReader reader(name);reader.setAutoTransform(true);
      if(!reader.read(&p.image)){warn("Imagen incompatible.");return;}
    }
    if(confirm())replace(p,svg&&!recovered?name:QString());
  }
  void closeEvent(QCloseEvent *e)override{
    if(!confirm()){e->ignore();return;}
    recovery.clear();e->accept();
  }
public:
  Preview(){
    resize(1080,700);
    auto area=new QScrollArea;area->setWidgetResizable(true);area->setWidget(canvas);setCentralWidget(area);
    auto bar=addToolBar("Archivo");bar->setMovable(false);
    bar->addAction("Abrir",QKeySequence::Open,this,[this]{open(QFileDialog::getOpenFileName(this,"Abrir",{},"SVG de DOCapture o imagen (*.svg *.png *.jpg *.jpeg *.webp)"));});
    bar->addAction("Pegar",QKeySequence::Paste,this,[this]{
      auto im=qApp->clipboard()->image();if(im.isNull()){warn("Copia una imagen antes de pegar.");return;}
      if(confirm())replace(Page{im,{}});
    });
    bar->addAction("Guardar SVG",QKeySequence::Save,this,[this]{save(false);});
    bar->addAction("Guardar como…",QKeySequence::SaveAs,this,[this]{save(true);});
    bar->addAction("Exportar PNG",this,[this]{
      if(canvas->doc().image.isNull()||canvas->inGesture())return;
      QString f=QFileDialog::getSaveFileName(this,"Copia sin capas","Captura.png","PNG (*.png)");
      if(f.isEmpty())return;
      if(!f.endsWith(".png",Qt::CaseInsensitive))f+=".png";
      QFile out(f);
      if(!out.open(QIODevice::NewOnly|QIODevice::WriteOnly)){warn("Elige un nombre de archivo nuevo.");return;}
      if(!canvas->renderImage().save(&out,"PNG")||!out.flush()){out.remove();warn("No se pudo exportar la imagen.");}
    });
    bar->addAction("Recuperar…",this,[this]{
      auto list=recovery.available();
      if(list.isEmpty()){warn("No hay copias de sesiones anteriores.");return;}
      open(QInputDialog::getItem(this,"Recuperar","Primero se muestra la copia más reciente",list,0,false),true);
    });
    bar->addSeparator();
    bar->addAction("Deshacer",QKeySequence::Undo,canvas,[this]{canvas->undo();});
    bar->addAction("Rehacer",QKeySequence::Redo,canvas,[this]{canvas->undo(true);});
    bar->addAction("Borrar",QKeySequence::Delete,canvas,&Canvas::erase);
    addToolBarBreak();bar=addToolBar("Anotaciones");bar->setMovable(false);
    auto group=new QActionGroup(this);
    for(auto entry:QList<QPair<QString,int>>{{"Mover",Move},{"Flecha",Arrow},{"Marco",Box},{"Óvalo",Oval},{"Paso",Step},
      {"Texto",Text},{"Lápiz",Pen},{"Resaltar",Highlight},{"Bocadillo",Bubble},{"Cubrir",Cover},{"Lupa",Lens},{"Desenfocar",Blur}}){
      auto act=bar->addAction(entry.first,canvas,[this,entry]{canvas->use(entry.second);});
      act->setCheckable(true);group->addAction(act);act->setChecked(entry.second==Move);
      connect(canvas,&Canvas::picked,act,[this,act,entry]{act->setChecked(canvas->tool==entry.second);});
    }
    bar->addSeparator();
    bar->addAction("Color",this,[this]{auto color=QColorDialog::getColor(canvas->ink,this);if(color.isValid())canvas->style(color,canvas->widthPx);});
    bar->addAction("Grosor",this,[this]{bool ok=false;int width=QInputDialog::getInt(this,"Grosor","Píxeles",canvas->widthPx,1,36,1,&ok);if(ok)canvas->style(canvas->ink,width);});
    connect(canvas,&Canvas::changed,this,[this]{refresh();});
    connect(&timer,&QTimer::timeout,this,[this]{if(dirty&&!canvas->inGesture())recovery.snapshot(canvas->doc());});
    recovery.warning=[this](QString s){statusBar()->showMessage(s);};timer.start(15000);
    statusBar()->showMessage("Abre un SVG de DOCapture o pega una imagen. El SVG conserva el fondo original.");
    refresh();
    auto args=qApp->arguments();
    if(args.size()>1)open(args[1]);
  }
};
int main(int argc,char **argv){
  QApplication app(argc,argv);
  app.setApplicationName("DOCapture SVG");
  Preview w;w.show();
  if(app.arguments().contains("--smoke"))QTimer::singleShot(100,&app,&QCoreApplication::quit);
  return app.exec();
}
