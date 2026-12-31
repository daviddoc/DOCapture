#include "repeat.h"
#include "detect.h"
#include "recovery.h"
#include "panels.h"
#include "profiles.h"
#include "commands.h"
#include "canvasview.h"
#include "tutorial.h"
#include "canvas.h"
#include "lens.h"
#include "mixer.h"
#include "pdfview.h"
#include "projectpath.h"
#include "region.h"
#include "studio.h"
#include "texttools.h"
#include <QtMultimedia>
#include <QtTest>
class EditorTest : public QObject {
  Q_OBJECT
  Canvas c;
  void drag(int tool, QPoint a, QPoint b) {
    c.use(tool);
    QTest::mousePress(&c, Qt::LeftButton, {}, a);
    QTest::mouseMove(&c, b);
    QTest::mouseRelease(&c, Qt::LeftButton, {}, b);
  }
private slots:
  void repeatGuard(){
    QSize size(1920,1080);
    QRect area(130,20,1790,1060);
    QVERIFY(repeatable("a","a",size,size,area));
    QVERIFY(!repeatable("a","b",size,size,area));
    QVERIFY(!repeatable("","",size,size,area));
    QVERIFY(!repeatable("a","a",size,QSize(1200,900),area));
    QVERIFY(!repeatable("a","a",size,size,area.translated(1,0)));
    QVERIFY(!repeatable("a","a",size,size,QRect()));
  }
  void detectPanel(){
    QImage im(420,240,QImage::Format_RGB32);
    im.fill(Qt::white);
    QVERIFY(controlsAt(im,{200,100}).isEmpty());
    QVERIFY(controlsAt(im,{-1,23}).isEmpty());
    QRect panel(10,14,380,200), control(80,60,220,80);
    QPainter painter(&im);
    painter.fillRect(panel,Qt::lightGray);
    painter.fillRect(control,Qt::blue);
    painter.drawText(control,Qt::AlignCenter,"Exportar");
    painter.end();
    auto items=controlsAt(im,{120,100});
    QCOMPARE(items.value(0),control);
    QVERIFY(items.contains(panel));
    Region picker(im);
    picker.resize(im.size());
    picker.detectElements();
    picker.show();
    QTest::mouseClick(&picker,Qt::LeftButton,{},QPoint(120,100));
    QCOMPARE(picker.selection(),control);
    QCOMPARE(picker.resultImage(),im.copy(control));
  }
  void elementManualDrag(){
    QImage im(640,350,QImage::Format_RGB32);
    im.fill(Qt::black);
    Region picker(im);
    picker.resize(im.size());
    picker.detectElements();
    picker.show();
    QTest::mousePress(&picker,Qt::LeftButton,{},QPoint(30,40));
    QTest::mouseRelease(&picker,Qt::LeftButton,{},QPoint(140,90));
    QCOMPARE(picker.selection(),QRect(30,40,110,50));
  }
  void largeTutorialRoundtrip(){
    QImage bg(3840,2160,QImage::Format_RGB32);bg.fill(Qt::white);
    Page doc{bg,{}};
    QImage badge(96,64,QImage::Format_RGB32);badge.fill(Qt::green);
    for(int n=0;n<200;++n){
      QPointF origin((n%20)*180+20,(n/20)*190+20);
      Mark mark{n%2?Arrow:Picture,origin,origin+QPointF(120,80),Qt::blue,4};
      if(mark.type==Picture)mark.asset=badge;
      doc.marks.append(mark);
    }
    c.load(doc);c.select(1);c.duplicate();c.undo();
    QVERIFY(c.canRedo());
    auto data=c.project();QVERIFY(!data.isEmpty());
    Canvas reopened;QVERIFY(reopened.restore(data));
    QCOMPARE(reopened.doc().marks.size(),200);
    QCOMPARE(reopened.doc().marks.at(0).asset.cacheKey(),reopened.doc().marks.at(198).asset.cacheKey());
    const auto output=reopened.renderImage();
    QCOMPARE(output.size(),bg.size());
    QVERIFY(output==c.renderImage());
    QVERIFY(!reopened.restore(data.left(data.size()/2)));
    QCOMPARE(reopened.doc().marks.size(),200);
    QVERIFY(reopened.renderImage()==output);
    c.undo(true);QCOMPARE(c.doc().marks.size(),201);
  }
  void snapshots(){
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QDir dir(tmp.path());
    auto files=[&]{return dir.entryList({"recovery-*.docap"},QDir::Files);};
    {
      Recovery writer(tmp.path());
      QString error;
      writer.warning=[&](QString message){error=message;};
      for(int i=1;i<=4;++i){
        Page doc=c.doc();doc.revision=i;doc.first=i;
        writer.snapshot(doc);
        // An open reader can prevent QSaveFile replacing the oldest slot on Windows.
        // Wait for this write to finish, then inspect all persisted revisions.
        QTRY_VERIFY_WITH_TIMEOUT(!writer.writing(),5000);
        QCoreApplication::processEvents();
        QVERIFY2(error.isEmpty(),qPrintable(error));
        auto present=[&]{
          for(auto f:files()){
            QFile file(dir.filePath(f));if(!file.open(QIODevice::ReadOnly))continue;
            Canvas restored;
            if(restored.restore(file.readAll()) && restored.doc().first==i)return true;
          }
          return false;
        };
        QVERIFY2(present(),qPrintable(QString("Missing revision %1 in %2").arg(i).arg(files().join(", "))));
        QCoreApplication::processEvents();
      }
      QCOMPARE(files().size(),3);
      QVERIFY(writer.available().isEmpty());
    }
    Recovery next(tmp.path());
    QCOMPARE(next.available().size(),3);
    next.snapshot(c.doc());
    QVERIFY(next.clear());
    QTest::qWait(100);
    QCOMPARE(files().size(),3);
    QCOMPARE(next.available().size(),3);
    next.snapshot(c.doc());
    QTRY_COMPARE(files().size(),4);
    QVERIFY(next.clear());
    QCOMPARE(files().size(),3);
  }
  void panelLayout(){
    QTemporaryDir tmp;
    QSettings cfg(tmp.filePath("ui.ini"),QSettings::IniFormat);
    QMenu menu;
    EditorPanels panels(cfg,new QWidget,new QWidget,new QWidget);
    panels.setup(&menu,true);panels.resize(800,550);panels.show();
    auto rail=panels.findChild<QDockWidget*>("rail");
    auto side=panels.findChild<QDockWidget*>("inspectorDock");
    QVERIFY(rail && side);
    for(auto dock:{rail,side}){
      dock->setFloating(true);QVERIFY(dock->isFloating());
    }
    panels.resetLayout();
    QVERIFY(!side->isFloating() && !rail->isFloating());
    QCOMPARE(panels.dockWidgetArea(rail),Qt::LeftDockWidgetArea);
    QCOMPARE(panels.dockWidgetArea(side),Qt::RightDockWidgetArea);
    panels.remember();QVERIFY(!cfg.value("panelState").toByteArray().isEmpty());
  }
  void compactInspector(){
    QTemporaryDir tmp;
    QSettings cfg(tmp.filePath("layout.ini"),QSettings::IniFormat);
    QMenu menu;
    auto tools=new QWidget;tools->setFixedWidth(90);
    auto panel=new QWidget;panel->setMinimumWidth(300);
    EditorPanels panels(cfg,tools,new QWidget,panel);
    panels.setup(&menu,true);
    QPushButton toggle;
    panels.bindInspector(&toggle);
    panels.resize(790,600);panels.show();
    auto side=panels.findChild<QDockWidget*>("inspectorDock");
    auto automatic=menu.findChild<QAction*>("autoInspector");
    QVERIFY(side && automatic);
    QTRY_VERIFY(side->isHidden());
    QTRY_VERIFY(panels.centralWidget()->width()>640);
    panels.resize(1100,600);
    QTRY_VERIFY(side->isVisible());
    panels.resize(790,600);
    QTRY_VERIFY(side->isHidden());
    toggle.click();
    QTRY_VERIFY(side->isVisible());
    QVERIFY(!automatic->isChecked());
    panels.resize(785,600);qApp->processEvents();
    QVERIFY(side->isVisible());
    automatic->setChecked(true);
    QTRY_VERIFY(side->isHidden());
    side->setFloating(true);
    QTRY_VERIFY(side->isVisible());
    panels.resetLayout();
    QTRY_VERIFY(side->isHidden());
  }
  void coveredEffects(){
    Canvas canvas;
    QImage bg(400,200,QImage::Format_ARGB32_Premultiplied);
    bg.fill(Qt::black);
    Mark cover{Cover,{76,76},{104,104},Qt::black,4};
    Mark picture{Picture,{76,76},{104,104},Qt::black,4};
    picture.asset=QImage(28,28,bg.format());
    picture.asset.fill(Qt::red);

    for(int type:{int(Lens),int(Mosaic),int(Blur)}){
      Mark effect{type,{0,0},{180,180},Qt::black,9};
      if(type==Lens){effect.a={90,90};effect.b={290,100};effect.width=4;}
      for(bool layer:{false,true}){
        Page page{bg,{}};
        if(layer)page.marks.append(picture);
        else {QPainter painter(&page.image);painter.fillRect(76,76,28,28,Qt::red);}
        page.marks.append(effect);
        auto red=[&](const Page &test){
          canvas.load(test);
          QImage output=canvas.renderImage();
          if(output.size()!=bg.size())return -1;
          int maximum=0;
          for(int y=0;y<output.height();++y)for(int x=0;x<output.width();++x)
            maximum=qMax(maximum,qRed(output.pixel(x,y)));
          return maximum;
        };
        int open=red(page);
        page.marks.append(cover);
        int masked=red(page);
        page.marks.move(page.marks.size()-1,0);
        int first=red(page);
        QVERIFY(open>0);
        QCOMPARE(masked,0);
        QCOMPARE(first,0);
      }
    }
  }
  void profileSchema(){
    QTemporaryDir tmp;
    QSettings cfg(tmp.filePath("capture.ini"),QSettings::IniFormat);
    cfg.setValue("privatePath","test");cfg.setValue("labels",true);
    cfg.setValue("icons","27");
    auto data=Profiles::snapshot(cfg,"ABC");
    QVERIFY(Profiles::valid(data,3));
    QVERIFY(!data.contains("privatePath"));
    QCOMPARE(data.value("icons").toInt(),27);
    data["keys"]=QJsonArray{"A","A","B"};
    QVERIFY(!Profiles::valid(data,3));
    data["keys"]=QJsonArray{"A","","B"};
    QVERIFY(Profiles::valid(data,3));
    data["icons"]=100;
    QVERIFY(!Profiles::valid(data,3));
  }
  void commandLookup(){
    Commands::Item item{"Edición","Numeración…","Ctrl+N",[]{}};
    QVERIFY(Commands::score(item,"NUMERACION")>0);
    QVERIFY(Commands::score(item,"edicion num")>=0);
    QVERIFY(Commands::score(item,"ctrl+n")>=0);
    QCOMPARE(Commands::score(item,"Exportar"),-1);
    QTemporaryDir tmp;
    QSettings settings(tmp.filePath("test.ini"),QSettings::IniFormat);
    int hit=0;
    QTimer::singleShot(0,this,[]{
      auto d=qApp->activeModalWidget();
      if(!d)return;
      auto search=d->findChild<QLineEdit*>();
      if(!search){d->close();return;}
      auto tree=d->findChild<QTreeWidget*>("commandResults");
      if(!tree || tree->columnCount()!=3 || tree->topLevelItemCount()!=2 ||
         tree->headerItem()->text(0)!="Comando" ||
         tree->headerItem()->text(1)!="Categoría" ||
         tree->headerItem()->text(2)!="Atajo"){
        d->close();return;
      }
      search->setText("elipse");
      if(tree->topLevelItemCount()!=1 || tree->topLevelItem(0)->text(0)!="Elipse" ||
         tree->topLevelItem(0)->text(1)!="Formas" ||
         tree->topLevelItem(0)->text(2)!="E"){
        d->close();return;
      }
      QTest::keyClick(search,Qt::Key_Return);
    });
    Commands::open(&c,{item,{"Formas","Elipse","E",[&]{++hit;}}},settings);
    QCOMPARE(hit,1);
    QCOMPARE(settings.value("commands/recent").toStringList().first(),QString("Formas/Elipse"));
  }
  void viewportNavigation(){
    auto image=new Canvas;
    CanvasView viewport(image);
    viewport.resize(540,370);
    QImage background(1600,1000,QImage::Format_RGB32);background.fill(Qt::white);
    image->load({background,{}});
    viewport.show();qApp->processEvents();
    auto fit=image->viewScale();
    QVERIFY(fit<1.);
    viewport.scale(-1);
    qApp->processEvents();
    QCOMPARE(image->viewScale(),1.);
    auto sample=[&](QPoint at){
      return (QPointF(image->mapFrom(viewport.viewport(),at))-QPointF(image->width()/2.,image->height()/2.))/image->viewScale();
    };
    QPoint at(156,91);
    auto before=sample(at);
    auto pos=image->mapFrom(viewport.viewport(),at);
    QWheelEvent wheel(pos,image->mapToGlobal(pos),{},QPoint(0,120),Qt::NoButton,
                      Qt::ControlModifier,Qt::NoScrollPhase,false);
    QApplication::sendEvent(image,&wheel);qApp->processEvents();
    QCOMPARE(image->viewScale(),1.25);
    QVERIFY(QLineF(sample(at),before).length()<2.);
    auto previous=viewport.horizontalScrollBar()->value();
    image->use(Arrow);
    QTest::keyPress(image,Qt::Key_Space);
    auto p=image->mapFrom(viewport.viewport(),at);
    QTest::mousePress(image,Qt::LeftButton,{},p);
    QTest::mouseMove(image,p+QPoint(35,0));
    QTest::mouseRelease(image,Qt::LeftButton,{},p);
    QTest::keyRelease(image,Qt::Key_Space);
    QCOMPARE(viewport.horizontalScrollBar()->value(),previous-35);
    QVERIFY(!image->inGesture() && image->doc().marks.isEmpty() && !image->canUndo());
    viewport.scale(0);qApp->processEvents();
    QVERIFY(qAbs(image->viewScale()-fit)<.01);
  }
  void sharedImages(){
    QImage photo(128,96,QImage::Format_RGB32);
    photo.fill(Qt::blue);
    QVERIFY(c.insertImage(photo,0,0));
    c.duplicate();
    auto root=QJsonDocument::fromJson(c.project()).object();
    QCOMPARE(root["version"].toInt(),6);
    auto rows=root["marks"].toArray();
    auto row=rows[1].toArray();
    QCOMPARE(row[10].toInt(-1),0);
    Canvas copy;
    QVERIFY(copy.restore(c.project()));
    QCOMPARE(copy.renderImage(),c.renderImage());
    QCOMPARE(copy.doc().marks.first().asset.cacheKey(),copy.doc().marks.last().asset.cacheKey());
    auto rev=copy.doc().revision;
    row[10]=1;
    rows[1]=row;root["marks"]=rows;
    QVERIFY(!copy.restore(QJsonDocument(root).toJson()));
    QCOMPARE(copy.doc().revision,rev);
    row[10]=rows[0].toArray()[10].toString();
    rows[1]=row;root["marks"]=rows;root["version"]=5;
    QVERIFY(copy.restore(QJsonDocument(root).toJson()));
    QCOMPARE(copy.doc().marks.first().asset.cacheKey(),copy.doc().marks.last().asset.cacheKey());
  }
  void interruptedDrag(){
    c.use(Box);
    QTest::mousePress(&c,Qt::LeftButton,{},QPoint(100,70));
    QVERIFY(c.inGesture());
    QImage blue(400,200,QImage::Format_RGB32);blue.fill(Qt::blue);
    c.load({blue,{}});
    QTest::mouseRelease(&c,Qt::LeftButton,{},QPoint(130,100));
    QCOMPARE(c.doc().image,blue);
    QVERIFY(!c.inGesture() && !c.canUndo());
  }
  void distinctRevisions(){
    auto saved=c.doc().revision;
    drag(Box,{30,30},{90,90});
    auto first=c.doc().revision;
    QVERIFY(first!=saved);
    c.undo();QCOMPARE(c.doc().revision,saved);
    c.undo(true);QCOMPARE(c.doc().revision,first);
    c.undo();drag(Oval,{30,30},{90,90});
    QVERIFY(c.doc().revision!=first && c.doc().revision!=saved);
  }
  void curveFootprint(){
    Mark arrow{Arrow,{20,25},{220,25},Qt::blue,4};
    arrow.variant=4;arrow.customPoint=true;arrow.control={120,205};
    c.load({c.doc().image,{arrow}});
    drag(Move,{19,19},{250,70});
    QCOMPARE(c.selected,-1);
    drag(Crop,{85,95},{185,165});
    QCOMPARE(c.doc().marks.size(),1);
    QCOMPARE(c.renderImage().pixelColor(50,35),QColor(Qt::blue));
    arrow.variant=7;arrow.angle=32;arrow.points<<QPointF(200,190);
    for(int i=0;i<=100;++i)
      QVERIFY(arrow.extent().contains(arrow.transform().map(arrow.curve().pointAtPercent(i/100.))));
  }
  void mixedStack(){
    Mark box{Box,{40,40},{120,110},Qt::red,3};box.fill=Qt::red;
    Mark pic{Picture,{40,40},{120,110},Qt::black,3};
    pic.asset=QImage(80,70,QImage::Format_RGB32);pic.asset.fill(Qt::blue);
    c.load({c.doc().image,{box,pic}});
    QCOMPARE(c.renderImage().pixelColor(70,70),QColor(Qt::blue));
    Canvas restored;
    QVERIFY(restored.restore(c.project()));
    QCOMPARE(restored.renderImage(),c.renderImage());
    auto legacy=QJsonDocument::fromJson(c.project()).object();
    legacy.remove("orderedLayers");
    QVERIFY(restored.restore(QJsonDocument(legacy).toJson()));
    QCOMPARE(restored.renderImage().pixelColor(70,70),QColor(Qt::red));
    c.select(1);c.reorder(-1);
    QCOMPARE(c.renderImage().pixelColor(70,70),QColor(Qt::red));
    c.undo();QCOMPARE(c.renderImage().pixelColor(70,70),QColor(Qt::blue));
    Mark cover{Cover,{50,50},{110,110},Qt::black,4};
    Mark lens{Lens,{80,80},{260,115},Qt::black,5};
    c.load({c.doc().image,{lens,pic,cover}});
    QCOMPARE(c.renderImage().pixelColor(280,115),QColor(Qt::black));
    QCOMPARE(c.renderImage().pixelColor(70,70),QColor(Qt::black));
  }
  void reviewClose(){
    bool blocked=false;
    QTimer::singleShot(0,this,[&]{
      auto dlg=qobject_cast<QDialog*>(qApp->activeModalWidget());
      if(!dlg)return;
      for(auto e:dlg->findChildren<QPlainTextEdit*>())
        if(!e->isReadOnly())e->insertPlainText("Corrección");
      auto answer=[dlg](QMessageBox::StandardButton choice){
        QTimer::singleShot(0,dlg,[choice]{
          if(auto box=qobject_cast<QMessageBox*>(qApp->activeModalWidget()))
            box->button(choice)->click();
        });
      };
      answer(QMessageBox::Cancel);
      dlg->reject();
      blocked=dlg->isVisible();
      if(blocked){answer(QMessageBox::Discard);dlg->accept();}
    });
    TextTools::review(nullptr,"Texto.","Prueba");
    QVERIFY(blocked);
  }
  void audioBurst(){
    Studio::Track track;
    QByteArray second(48000*4,1);
    track.append(second,Studio::stereo());
    auto pcm=track.take(48000);
    QVERIFY(!pcm.endsWith(QByteArray(960*4,0)));
    QVERIFY(!track.overflow);
    track.append(second.repeated(5),Studio::stereo());
    QVERIFY(track.overflow);
    track.clear();QVERIFY(!track.overflow);
  }
  void loupeMarker(){
    QImage page(640,480,QImage::Format_RGB32);
    page.fill(QColor("#f4f7fc"));
    QPainter painter(&page);
    painter.fillRect(0,0,180,480,QColor("#254c85"));
    painter.fillRect(0,0,640,150,QColor("#8bcaff"));
    painter.end();
    Region region(page);
    region.resize(page.size());
    region.show();
    QCoreApplication::processEvents();
    QPointF pos(180,150);
    QMouseEvent move(QEvent::MouseMove,pos,pos,Qt::NoButton,Qt::NoButton,Qt::NoModifier);
    QApplication::sendEvent(&region,&move);
    QList<QImage> shots;
    for(int i=0;i<3;++i){
      QCOMPARE(region.markerStyle(),i);
      shots<<region.grab().toImage();
      QTest::keyClick(&region,Qt::Key_X);
    }
    QCOMPARE(region.markerStyle(),0);
    QVERIFY(shots[0]!=shots[1] && shots[1]!=shots[2] && shots[2]!=shots[0]);
    QTest::keyClick(&region,Qt::Key_A,Qt::ControlModifier);
    QCOMPARE(region.resultImage().pixelColor(180,150),page.pixelColor(180,150));
    if(qEnvironmentVariableIsSet("DOCAPTURE_MARKER_PREVIEW")){
      QImage out(720,272,QImage::Format_RGB32);
      out.fill(QColor("#191f29"));
      QPainter p(&out);
      p.setPen(QColor("#dbeafe"));
      QFont f=p.font();f.setPixelSize(18);f.setBold(true);p.setFont(f);
      QStringList labels{"Cruz","Cuadrado","Cruz y cuadrado"};
      for(int i=0;i<3;i++){
        p.drawText(QRect(i*240,6,240,44),Qt::AlignCenter,labels[i]);
        p.drawImage(QRect(i*240+22,54,196,200),shots[i],QRect(182,165,196,200));
      }
      p.end();
      QVERIFY(out.save("DOCapture-Lupa-" DOCAPTURE_VERSION ".png"));
    }
  }
  void layerControls(){
    Canvas editor;
    QImage bg(240,150,QImage::Format_RGB32);
    bg.fill(Qt::white);
    Mark m{Highlight,{10,10},{70,70},Qt::red,5};
    editor.load({bg,{m}});
    int full=editor.renderImage().pixelColor(30,30).green();
    QVERIFY(editor.layer(0,true,true,50,"Ejemplo"));
    int half=editor.renderImage().pixelColor(30,30).green();
    QVERIFY(full<half && half<255);
    editor.select(0);
    editor.erase();
    editor.style(Qt::blue,8);
    QCOMPARE(editor.doc().marks.size(),1);
    QCOMPARE(editor.doc().marks.first().width,5);
    QVERIFY(editor.layer(0,false,false,50,"Ejemplo"));
    QCOMPARE(editor.renderImage().pixelColor(30,30),QColor(Qt::white));
    editor.undo();
    QCOMPARE(editor.renderImage().pixelColor(30,30).green(),half);
    editor.backdrop(12,QColor("#2563eb"),Qt::black);
    Canvas other;
    QVERIFY(other.restore(editor.project()));
    QCOMPARE(other.renderImage().size(),QSize(264,174));
    QCOMPARE(other.renderImage(),editor.renderImage());
    QCOMPARE(other.doc().marks.first().name,QString("Ejemplo"));
    QVERIFY(other.doc().marks.first().locked);
    m.type=Cover;
    editor.load({bg,{m}});
    editor.layer(0,false,false,0,"Datos");
    QCOMPARE(editor.renderImage().pixelColor(30,30),QColor(Qt::black));
    QVERIFY(editor.doc().marks[0].visible);
    QCOMPARE(editor.doc().marks[0].opacity,100);
  }
  void arrangeLayers(){
    Canvas editor;
    QImage bg(300,180,QImage::Format_RGB32);
    bg.fill(Qt::white);
    Mark a{Box,{10,10},{50,60},Qt::red,3};
    auto b=a,d=a;
    b.shift({65,20});d.shift({200,60});
    editor.load({bg,{a,b,d}});
    QVERIFY(editor.arrange({2,0,1},3));
    QVERIFY(editor.arrange({1,0,2},6));
    QCOMPARE(editor.doc().marks[1].a,QPointF(110,10));
    QVERIFY(editor.arrange({0,1},8));
    QVERIFY(!editor.arrange({1,2},8));
    Canvas other;
    QVERIFY(other.restore(editor.project()));
    QVERIFY(other.doc().marks[1].group>0);
    QVERIFY(other.arrange({0},9));
    QCOMPARE(other.doc().marks[1].group,0);
    a.type=Arrow;
    a.variant=4;
    b.type=Arrow;
    b.variant=5;
    editor.load({bg,{a,b}});
    QVERIFY(other.restore(editor.project()));
    QCOMPARE(other.doc().marks[1].variant,5);
    QCOMPARE(editor.renderImage(),other.renderImage());
    auto root=QJsonDocument::fromJson(editor.project()).object();
    root["version"]=2;
    QJsonArray rows;
    auto row=root["marks"].toArray().first().toArray();
    while(row.size()>11)row.removeLast();
    row[9]=0;
    rows.append(row);
    root["marks"]=rows;
    QVERIFY(other.restore(QJsonDocument(root).toJson()));
    QVERIFY(other.doc().marks.first().visible);
    QCOMPARE(other.doc().marks.first().opacity,100);
  }
  void tutorialLayers(){
    Studio::Tutorial fx;
    QImage frame(640,360,QImage::Format_RGB32);
    frame.fill(Qt::black);
    auto original=frame.copy();
    fx.paint(frame);
    QCOMPARE(frame,original);
    fx.halo=true;
    fx.point({.5,.5},false);
    fx.paint(frame);
    QVERIFY(frame.pixelColor(320,180)!=QColor(Qt::black));
    fx.halo=false;
    fx.board=true;
    fx.ink().append(Studio::Tutorial::Mark{Qt::red,QPolygonF()});
    fx.ink().last().points<<QPointF(.25,.5)<<QPointF(.75,.5);
    fx.paint(frame);
    QCOMPARE(frame.pixelColor(2,2),QColor("#162537"));
    QCOMPARE(frame.pixelColor(320,180),QColor(Qt::red));
    fx.board=false;
    QVERIFY(fx.ink().isEmpty());
    fx.clicks=true;
    fx.point({.7,.3},true);
    QVERIFY(fx.flash.isValid());
    fx.clicks=false;
    fx.zoom=true;
    fx.point({.5,.5},false);
    frame.fill(Qt::black);
    for(int x=315;x<325;x++) for(int y=175;y<185;y++) frame.setPixelColor(x,y,Qt::white);
    fx.paint(frame);
    QVERIFY(frame.pixelColor(326,180)!=QColor(Qt::black) || frame.pixelColor(314,180)!=QColor(Qt::black));
  }
  void tutorialDynamics(){
    auto pcm=[](qint16 v){
      return QByteArray(reinterpret_cast<const char*>(&v),2).repeated(1920);
    };
    Studio::Dynamics fx;
    auto loud=pcm(5000), pc=pcm(10000), dry=pc;
    fx.process(loud,pc);
    QCOMPARE(pc,dry);
    fx.duck=fx.gate=true;
    for(int i=0;i<5;i++){
      pc=dry;
      fx.process(loud,pc);
    }
    QVERIFY(fx.pcGain<.26f);
    QCOMPARE(dry,pcm(10000));
    QCOMPARE(loud,pcm(5000));
    for(int i=0;i<60;i++){
      auto quiet=pcm(90);
      pc=dry;
      fx.process(quiet,pc);
    }
    QVERIFY(fx.micGain<.09f);
    QVERIFY(fx.pcGain>.99f);
  }
  void audioLevels() {
    auto mono = Studio::stereo();
    mono.setSampleRate(24000);
    mono.setChannelCount(1);
    qint16 sample = 16000;
    QByteArray input(reinterpret_cast<const char *>(&sample), 2);
    Studio::Track voice;
    voice.gain = 50;
    voice.append(input.left(1), mono);
    voice.append(input.mid(1), mono);
    auto data = voice.take(2);
    for (int i = 0; i < 4; i++) {
      qint16 result;
      memcpy(&result, data.constData() + 2 * i, 2);
      QVERIFY(qAbs(int(result) - 8000) < 3);
    }
    voice.append(input, mono);
    voice.muted = true;
    QCOMPARE(voice.take(2), QByteArray(8, 0));
    qint16 values[] = {30000, -25000};
    QByteArray loud(reinterpret_cast<const char *>(values), 4);
    auto mix = Studio::mix(loud, loud);
    memcpy(values, mix.constData(), 4);
    QCOMPARE(int(values[0]), 32767);
    QCOMPARE(int(values[1]), -32768);
  }
  void wavOutput() {
    QTemporaryDir d;
    QString path = d.filePath("voz.wav");
    Studio::Wave file;
    QVERIFY(file.begin(path));
    QVERIFY(file.write(QByteArray(192000, 0)));
    QVERIFY(file.close());
    QFile input(path);
    QVERIFY(input.open(QIODevice::ReadOnly));
    QCOMPARE(input.size(), 192044);
    QCOMPARE(input.read(4), QByteArray("RIFF"));
    input.seek(40);
    QDataStream in(&input);
    in.setByteOrder(QDataStream::LittleEndian);
    quint32 bytes;
    in >> bytes;
    QCOMPARE(bytes, 192000u);
    input.close();
    QVERIFY(!file.begin(path));
    QCOMPARE(QFileInfo(path).size(), 192044);
  }
  void studioPlacement(){
    QImage screen(800,450,QImage::Format_RGB32),camera(200,100,QImage::Format_RGB32);
    screen.fill(Qt::white);
    camera.fill(Qt::red);
    for(int shape:{0,1,2}) for(auto pos:{QPointF(0,0),QPointF(.45,.25),QPointF(1,1)}){
      auto r=Studio::cameraBox(screen.size(),shape,0,30,pos);
      QVERIFY(QRectF(screen.rect()).contains(r));
      auto smaller=Studio::cameraBox(QSize(400,225),shape,0,30,pos);
      QCOMPARE(smaller.center()*2,r.center());
      auto frame=Studio::compose(screen,camera,{},screen.size(),shape,0,30,false,pos);
      QCOMPARE(frame.pixelColor(r.center().toPoint()),QColor(Qt::red));
      QCOMPARE(frame.pixelColor(400,440),QColor(Qt::white));
    }
  }
  void studioScreen() {
    if (!qEnvironmentVariableIsSet("DOCAPTURE_TEST_VIRTUAL_SCREEN"))
      QSKIP("Solo en la pantalla virtual del CI");
    QScreenCapture screen;
    QVideoSink sink;
    QMediaCaptureSession session;
    session.setScreenCapture(&screen);
    session.setVideoSink(&sink);
    QWidget fixture;
    fixture.setStyleSheet("background:#23aa65");
    fixture.resize(320, 200);
    fixture.show();
    QVERIFY(QTest::qWaitForWindowExposed(&fixture));
    screen.setScreen(fixture.screen());
    screen.start();
    QTRY_VERIFY_WITH_TIMEOUT(sink.videoFrame().isValid(), 10000);
    auto image = sink.videoFrame().toImage();
    QVERIFY(!image.isNull());
    auto center = fixture.mapToGlobal(fixture.rect().center());
    auto rgb = image.pixelColor(center);
    QVERIFY(rgb.green() > rgb.red() + 30);
    screen.stop();
  }
  void studioLayout() {
    QCOMPARE(Studio::cropRect({800, 600}, {.25, .25, .5, .5}),
             QRect(200, 150, 400, 300));
    QImage bg(800, 600, QImage::Format_RGB32);
    bg.fill(Qt::black);
    QImage camera(160, 90, QImage::Format_RGB32);
    camera.fill(Qt::red);
    auto circle = Studio::compose(bg, camera, {}, bg.size(), 0, 1, 20, false);
    auto square = Studio::compose(bg, camera, {}, bg.size(), 1, 1, 20, false);
    QCOMPARE(circle.pixelColor(719, 519), QColor(Qt::red));
    QCOMPARE(circle.pixelColor(666, 466), QColor(Qt::black));
    QCOMPARE(square.pixelColor(666, 466), QColor(Qt::red));
    QVERIFY(
        Studio::compose(bg, {}, QRectF(2, 2, 1, 1), bg.size(), 0, 1, 20, false)
            .isNull());
  }

  void regionTextKeys() {
    QImage image(800, 500, QImage::Format_RGB32);
    image.fill(Qt::white);
    Region picker(image);
    picker.show();
    QTest::keyClick(&picker, Qt::Key_A, Qt::ControlModifier);
    QTest::keyClick(&picker, Qt::Key_M);
    QCOMPARE(picker.result(), 0);
    QTest::keyClick(&picker, Qt::Key_L);
    QCOMPARE(picker.result(), int(Region::Lens));
    Region direct(image);
    direct.show();
    QTest::keyClick(&direct, Qt::Key_A, Qt::ControlModifier);
    QTest::keyClick(&direct, Qt::Key_T);
    QCOMPARE(direct.result(), int(Region::QuickText));
  }
  void projectSuffix() {
    QVERIFY(ProjectPath::accepts("v1.DOCACAP"));
    QVERIFY(ProjectPath::accepts("v2.docap"));
    QVERIFY(!ProjectPath::accepts("v2.docap.png"));
    QCOMPARE(ProjectPath::output("prueba.DOCACAP"), QString("prueba.docap"));
    QCOMPARE(ProjectPath::output("prueba.docap"), QString("prueba.docap"));
    QCOMPARE(ProjectPath::output("lección.1"), QString("lección.1.docap"));
    QVERIFY(ProjectPath::output("").isEmpty());
  }
  void lensRectangles() {
    // OCR reports the first lines of both labels before their second lines.
    const QByteArray data =
        "5\t1\t1\t1\t1\t1\t12\t20\t60\t12\t90\tArchivos\n"
        "5\t1\t1\t1\t1\t2\t130\t19\t40\t12\t90\tNotas\n"
        "5\t1\t1\t1\t2\t1\t10\t40\t65\t12\t90\trecientes\n"
        "5\t1\t1\t1\t2\t2\t156\t41\t38\t12\t90\tclase\n"
        "5\t1\t1\t1\t2\t3\t130\t40\t20\t12\t90\tde\n";
    QTemporaryDir tmp;
    QSettings cfg(tmp.filePath("lens.ini"), QSettings::IniFormat);
    QImage bg(220,100,QImage::Format_RGB32);
    bg.fill(Qt::white);
    bool ran = false;
    QTimer::singleShot(40, &c, [&] {
      auto dlg = qobject_cast<QDialog*>(qApp->activeModalWidget());
      QVERIFY(dlg);
      auto close = qScopeGuard([&] { dlg->reject(); });
      auto view = dlg->findChild<QGraphicsView*>();
      auto preview = dlg->findChild<QPlainTextEdit*>();
      auto join = dlg->findChild<QCheckBox*>("joinLines");
      auto linear = dlg->findChild<QPushButton*>("textMode");
      QVERIFY(view && preview && join && linear);
      auto sweep = [&](QPointF a, QPointF b, Qt::KeyboardModifiers mods = {}) {
        QTest::mousePress(view->viewport(), Qt::LeftButton, mods, view->mapFromScene(a));
        QTest::mouseMove(view->viewport(), view->mapFromScene(b));
        QTest::mouseRelease(view->viewport(), Qt::LeftButton, mods, view->mapFromScene(b));
        return preview->toPlainText();
      };
      QCOMPARE(sweep({202,62},{120,12}),QString("Notas\nde clase"));
      QCOMPARE(sweep({8,13},{133,58},Qt::ControlModifier),
               QString("Notas\nde clase\n\nArchivos\nrecientes"));
      join->click();
      QCOMPARE(preview->toPlainText(),QString("Notas de clase\nArchivos recientes"));
      sweep({5,5},{210,65},Qt::ControlModifier);
      QCOMPARE(preview->toPlainText(),QString("Notas de clase\nArchivos recientes"));
      QCOMPARE(sweep({81,15},{121,60}),QString());
      view->scale(.75,.75);
      QCOMPARE(sweep({8,13},{133,58}),QString("Archivos recientes"));
      QCOMPARE(sweep({21,26},{21,26}),QString("Archivos"));
      linear->click();
      QCOMPARE(sweep({21,26},{140,26}),QString("Archivos Notas"));
      QCOMPARE(sweep({8,13},{110,58},Qt::ShiftModifier),QString("Archivos recientes"));
      auto copy=dlg->findChild<QPushButton*>("primary");
      QVERIFY(copy);
      auto cursor=preview->textCursor();
      cursor.setPosition(0);
      cursor.setPosition(8,QTextCursor::KeepAnchor);
      preview->setTextCursor(cursor);
      QCOMPARE(copy->text(),QString("Copiar fragmento"));
      if(qApp->platformName()=="offscreen"){
        copy->click();
        QCOMPARE(qApp->clipboard()->text(),QString("Archivos"));
      }
      cursor.clearSelection();
      preview->setTextCursor(cursor);
      QCOMPARE(copy->text(),QString("Copiar texto"));
      if(qApp->platformName()=="offscreen"){
        copy->click();
        QCOMPARE(qApp->clipboard()->text(),preview->toPlainText());
      }
      ran = true;
    });
    OcrLens::show(&c,bg,data,cfg);
    QVERIFY(ran);
    QVERIFY(cfg.value("lens/join").toBool());
    QVERIFY(!cfg.value("lens/rectangle").toBool());
  }
  void lensSelection() {
    auto words =
        OcrLens::parse("5\t1\t1\t1\t1\t1\t1\t1\t20\t12\t94.5\t¡Hola\r\n"
                       "5\t1\t1\t1\t1\t2\t23\t1\t20\t12\t81\tmundo!\n"
                       "5\t1\t1\t1\t2\t1\t1\t25\t20\t12\t45\tLínea\n"
                       "5\t1\t2\t1\t1\t1\t2\t55\t20\t12\t88\tMás\n"
                       "5\t1\t2\t1\t1\t2\t99\t55\t20\t12\t88\tFuera\n"
                       "5\t1\t2\t1\t1\t2\tx\t55\t20\t12\t88\tError\n",
                       {100, 100});
    QCOMPARE(words.size(), 4);
    QCOMPARE(words.first().rect, QRect(1, 1, 20, 12));
    QCOMPARE(OcrLens::selection(words, 3, 0),
             QString("¡Hola mundo!\nLínea\n\nMás"));
    QCOMPARE(OcrLens::selection(words, 1, 1), QString("mundo!"));
    QVERIFY(OcrLens::selection(words, -1, 1).isEmpty());
  }
  void pdfIntervals() {
    QCOMPARE(PdfView::pages(" 3, 1-3, 5 ", 5), QList<int>({2, 0, 1, 4}));
    for (QString s :
         {"0", "", ",2", "1,", "2-1", "1-6", "3.5", "99999999999999"})
      QVERIFY(PdfView::pages(s, 5).isEmpty());
  }
  void pdfDocument() {
    QTemporaryDir dir;
    QString path = dir.filePath("sesión.pdf");
    // Both platforms must read the same PDF, independent of installed fonts.
    QVERIFY(QFile::copy(QFINDTESTDATA("pages.pdf"), path));
    QPdfDocument pdf(nullptr);
    QCOMPARE(pdf.load(path), QPdfDocument::Error::None);
    QCOMPARE(pdf.pageCount(), 2);
    QVERIFY(pdf.getAllText(0).text().contains("DOCapture"));
    QVERIFY(pdf.getAllText(1).text().trimmed().isEmpty());
    auto img = PdfView::render(pdf, 1, 1000);
    QCOMPARE(img.height(), 1000);
    auto crop = PdfView::render(pdf, 1, 1000, {0, 0, .5, .5});
    QCOMPARE(crop.height(), 500);
    QCOMPARE(crop.width(), (img.width() + 1) / 2);
    QVERIFY(PdfView::render(pdf, 2, 100).isNull());
    QVERIFY(PdfView::render(pdf, 0, 100, {2, 2, 1, 1}).isNull());
  }
  void cleanupSpanish() {
    auto s = TextTools::normalize(
        "La comprensión lec-\r\ntora resulta  esencial\r\npara aprender "
        ".\r\n\r\n• Leer\r\n• Escribir");
    auto changes = TextTools::suggest(s);
    QCOMPARE(changes.size(), 4);
    QCOMPARE(TextTools::apply(s, changes),
             QString("La comprensión lectora resulta esencial para "
                     "aprender.\n\n• Leer\n• Escribir"));
    changes[0].enabled = false;
    QVERIFY(TextTools::apply(s, changes).contains("lec-\ntora"));
    for (auto &c : changes)
      c.enabled = false;
    QCOMPARE(TextTools::apply(s, changes), s);
  }
  void recurringMargins() {
    QString s = "CFIE Valladolid\nLectura y escritura.\nPágina 1\n\fCFIE "
                "Valladolid\nTexto diferente.\nPágina 2\n\f";
    auto changes = TextTools::suggest(s);
    QCOMPARE(changes.size(), 4);
    QCOMPARE(TextTools::apply(s, changes), s);
    for (auto &c : changes) {
      QCOMPARE(int(c.rule), int(TextTools::Margin));
      c.enabled = true;
    }
    auto result = TextTools::apply(s, changes);
    QCOMPARE(result, QString("Lectura y escritura.\n\fTexto diferente.\n\f"));
    QVERIFY(!TextTools::suggest("Un título\nTexto\n1").size());
  }
  void protectListsAndLinks() {
    QString s = "FECHA DEL CURSO\nenero de "
                "2027\n\nhttps://ejemplo.es/dos-\npartes\n\n1. "
                "Introducción\n2. Contenido\n\n    a   =   b\n\nA\tB\n123,50 €";
    QCOMPARE(TextTools::apply(s, TextTools::suggest(s)), s);
    QCOMPARE(TextTools::format("• á\f▪ ñ", true), QString("- á\n\n---\n\n- ñ"));
  }
  void preprocess() {
    QImage img(23, 12, QImage::Format_RGB32);
    img.fill(Qt::white);
    img.setPixelColor(2, 2, Qt::black);
    auto out = TextTools::prepare(img, 3, 0, false);
    QCOMPARE(out.pixelColor(2, 2), QColor(Qt::black));
    QCOMPARE(out.pixelColor(0, 0), QColor(Qt::white));
    QCOMPARE(TextTools::prepare(img, 2, 0, false).pixelColor(2, 2),
             QColor(Qt::white));
    QCOMPARE(TextTools::prepare(img, 1, 1, true).size(), QSize(24, 46));
    QCOMPARE(TextTools::languages(
                 "List of available languages (3):\r\neng\r\nspa\r\nosd\r\n"),
             QStringList({"spa", "eng", "spa+eng"}));
  }
  void reviewDecisions() {
    QString s = "La comprensión lec-\ntora es  esencial.";
    bool correct = false;
    QTimer::singleShot(0, this, [&] {
      auto dlg = qobject_cast<QDialog *>(qApp->activeModalWidget());
      if (!dlg)
        return;
      auto list = dlg->findChild<QListWidget *>();
      QPlainTextEdit *out = nullptr;
      for (auto e : dlg->findChildren<QPlainTextEdit *>())
        if (!e->isReadOnly())
          out = e;
      if (list && out && list->count() == 2 &&
          out->toPlainText() == "La comprensión lectora es esencial.") {
        list->item(0)->setCheckState(Qt::Unchecked);
        correct =
            out->toPlainText() == "La comprensión lec-\ntora es esencial.";
      }
      QTimer::singleShot(0,dlg,[]{
        if(auto box=qobject_cast<QMessageBox*>(qApp->activeModalWidget()))
          box->button(QMessageBox::Discard)->click();
      });
      dlg->accept();
    });
    TextTools::review(nullptr, s, "Prueba");
    QVERIFY(correct);
  }
  void composeAndReopen() {
    QImage extra(90, 60, QImage::Format_RGB32);
    extra.fill(Qt::red);
    QVERIFY(c.insertImage(extra, 1, 16));
    QCOMPARE(c.doc().image.size(), QSize(506, 200));
    QCOMPARE(c.renderImage().pixelColor(450, 30), QColor(Qt::red));
    c.variant(Picture, 3);
    c.numbering(26, true);
    QCOMPARE(c.doc().label(0), QString("Z"));
    QCOMPARE(c.doc().label(1), QString("AA"));
    Canvas b;
    QVERIFY(b.restore(c.project()));
    QCOMPARE(b.renderImage(), c.renderImage());
    QCOMPARE(b.doc().marks[0].variant, 3);
    b.select(0);
    b.erase();
    QCOMPARE(b.renderImage().pixelColor(450, 30).alpha(), 0);
    b.undo();
    QCOMPARE(b.renderImage(), c.renderImage());
  }
  void filters() {
    QImage im(400, 200, QImage::Format_RGB32);
    im.fill(Qt::red);
    c.load({im, {}});
    c.repaint();
    c.colors(0, 0, -100);
    auto gray = c.renderImage().pixelColor(0, 0);
    QCOMPARE(gray.red(), gray.green());
    QCOMPARE(gray.green(), gray.blue());
    QCOMPARE(c.doc().image.pixelColor(10, 10), QColor(Qt::red));
    c.undo();
    QCOMPARE(c.renderImage().pixelColor(0, 0), QColor(Qt::red));
    drag(Focus, {50, 50}, {150, 150});
    QCOMPARE(c.renderImage().pixelColor(90, 90), QColor(Qt::red));
    QVERIFY(c.renderImage().pixelColor(300, 80).red() < 200);
  }
  void effects() {
    QImage im(400, 200, QImage::Format_RGB32);
    im.fill(Qt::black);
    im.setPixelColor(80, 80, Qt::white);
    c.load({im, {}});
    c.repaint();
    for (int t : {Blur, Mosaic}) {
      drag(t, {50, 50}, {150, 150});
      QVERIFY(c.renderImage().pixelColor(80, 80).red() < 100);
      c.undo();
      QCOMPARE(c.renderImage().pixelColor(80, 80), QColor(Qt::white));
    }
    drag(Cover, {40, 40}, {150, 150});
    drag(Lens, {95, 95}, {310, 105});
    QCOMPARE(c.renderImage().pixelColor(295, 90), QColor(Qt::black));
  }
  void styleAndOrder() {
    c.defaults[Arrow] = 1;
    drag(Arrow, {50, 40}, {120, 80});
    QCOMPARE(c.doc().marks[0].variant, 1);
    c.duplicate();
    QCOMPARE(c.doc().marks.size(), 2);
    c.variant(Arrow, 2);
    c.reorder(-1);
    QCOMPARE(c.doc().marks[0].variant, 2);
    c.undo();
    QCOMPARE(c.doc().marks[0].variant, 1);
    c.defaults[Arrow] = 0;
  }
  void legacy() {
    // Fixed v1 JSON avoids single-element initializer list ambiguity on MSVC.
    const QByteArray fixture =
        R"v1({"version":1,"png":"iVBORw0KGgoAAAANSUhEUgAAAKAAAACgCAIAAAAErfB6AAABg0lEQVR4nO3RAQkAMAzAsPk3vak4h5IoKHSWtPkdwFsGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcZ3CcwXEGxxkcd+rt5XfrBoUdAAAAAElFTkSuQmCC","marks":[[5,80,80,80,80,"#ffee00",6,"",[]]]})v1";
    QVERIFY(c.restore(fixture));
    QCOMPARE(c.doc().image.size(), QSize(160, 160));
    QCOMPARE(c.doc().marks.size(), 1);
    QCOMPARE(c.doc().marks.first().type, int(Step));
    QCOMPARE(c.doc().marks.first().variant, 0);
    auto bytes = c.project();
    Canvas copy;
    QVERIFY(copy.restore(bytes));
    QCOMPARE(copy.renderImage(), c.renderImage());
  }
  void regionGuides(){
    QImage img(800,600,QImage::Format_RGB32);img.fill(Qt::white);
    Region r(img);r.resize(img.size());r.show();qApp->processEvents();
    auto move=[&](int x,int y,Qt::CursorShape expected){
      QPointF pt(x,y);
      QMouseEvent ev(QEvent::MouseMove,pt,r.mapToGlobal(pt),Qt::NoButton,Qt::NoButton,Qt::NoModifier);
      QApplication::sendEvent(&r,&ev);
      QCOMPARE(r.cursor().shape(),expected);
    };
    move(200,150,Qt::CrossCursor);
    auto before=r.grab().toImage();before.setDevicePixelRatio(1);
    QTest::mousePress(&r,Qt::LeftButton,{},QPoint(200,150));
    QTest::mouseRelease(&r,Qt::LeftButton,{},QPoint(600,450));
    QCOMPARE(r.cursor().shape(),Qt::SizeFDiagCursor);
    for(int y:{150,450}){
      move(200,y,y==150?Qt::SizeFDiagCursor:Qt::SizeBDiagCursor);
      move(600,y,y==150?Qt::SizeBDiagCursor:Qt::SizeFDiagCursor);
      move(400,y,Qt::SizeVerCursor);
    }
    for(int x:{200,600})move(x,300,Qt::SizeHorCursor);
    move(400,300,Qt::SizeAllCursor);
    move(100,300,Qt::CrossCursor);
    auto after=r.grab().toImage();
    if(after.size()==img.size()){
      for(int y:{150,450})for(int x:{30,720})
        QVERIFY(after.copy(x,y-1,36,3)!=after.copy(x,y+5,36,3));
      for(int x:{200,600})for(int y:{65,545})
        QVERIFY(after.copy(x-1,y,3,36)!=after.copy(x+5,y,3,36));
      QVERIFY(before.copy(30,149,36,3)!=before.copy(30,155,36,3));
      QVERIFY(before.copy(199,65,3,36)!=before.copy(205,65,3,36));
    }
    QCOMPARE(r.resultImage(),img.copy(200,150,400,300));
  }
  void selectReverseAndScale() {
    QImage img(1600, 800, QImage::Format_RGB32);
    img.fill(Qt::red);
    img.setPixelColor(200, 100, Qt::cyan);
    Region r(img);
    r.resize(800, 600);
    r.show();
    QCoreApplication::processEvents();
    QTest::mousePress(&r, Qt::LeftButton, {}, QPoint(500, 350));
    QTest::mouseRelease(&r, Qt::LeftButton, {}, QPoint(100, 150));
    QCOMPARE(r.selection(), QRect(200, 100, 800, 400));
    QCOMPARE(r.resultImage().pixelColor(0, 0), QColor(Qt::cyan));
    QTest::keyClick(&r, Qt::Key_Right);
    QTest::keyClick(&r, Qt::Key_Left, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(r.selection(), QRect(201, 100, 790, 400));
    QTest::keyClick(&r, Qt::Key_C, Qt::ControlModifier);
    QCOMPARE(r.result(), int(Region::Copy));
  }
  void repeatAndMove() {
    Region r(c.doc().image, QRect(20, 30, 120, 70));
    r.resize(800, 400);
    r.show();
    QTest::keyClick(&r, Qt::Key_R);
    QCOMPARE(r.selection(), QRect(20, 30, 120, 70));
    QTest::mousePress(&r, Qt::LeftButton, {}, QPoint(90, 110));
    QTest::mouseRelease(&r, Qt::LeftButton, {}, QPoint(10, 10));
    QCOMPARE(r.selection(), QRect(0, 0, 120, 70));
    QTest::mousePress(&r, Qt::LeftButton, {}, QPoint(240, 140));
    QTest::mouseRelease(&r, Qt::LeftButton, {}, QPoint(320, 180));
    QCOMPARE(r.selection(), QRect(0, 0, 160, 90));
    QTest::keyClick(&r, Qt::Key_A, Qt::ControlModifier);
    QCOMPARE(r.selection(), c.doc().image.rect());
    QTest::keyClick(&r, Qt::Key_Escape);
    QCOMPARE(r.result(), int(QDialog::Rejected));
  }
  void emptyAndBoundaries() {
    Region r(c.doc().image, QRect(500, 30, 5, 5));
    r.resize(800, 400);
    r.show();
    QTest::keyClick(&r, Qt::Key_R);
    QVERIFY(r.selection().isEmpty());
    QTest::keyClick(&r, Qt::Key_Return);
    QVERIFY(r.isVisible());
    QTest::keyClick(&r, Qt::Key_A, Qt::ControlModifier);
    QTest::keyClick(&r, Qt::Key_Right);
    QTest::keyClick(&r, Qt::Key_Down, Qt::ControlModifier);
    QCOMPARE(r.selection(), c.doc().image.rect());
    QTest::keyClick(&r, Qt::Key_F);
    QCOMPARE(r.result(), int(Region::Pin));
  }
  void init() {
    QImage im(400, 200, QImage::Format_RGB32);
    im.fill(Qt::white);
    c.resize(430, 230);
    c.load({im, {}});
    c.show();
    c.repaint();
    QCoreApplication::processEvents();
  }
  void spanDisplays(){
    if(!qEnvironmentVariableIsSet("DOCAPTURE_TWO_DISPLAYS")) QSKIP("Requires virtual display layout");
    auto screens=qApp->screens();
    QCOMPARE(screens.size(),2);
    QImage img(1800,600,QImage::Format_RGB32);
    img.fill(Qt::blue);
    QPainter painter(&img);
    painter.fillRect(900,0,900,600,Qt::red);
    painter.end();
    Region picker(img);
    QTimer::singleShot(60,&picker,[&]{
      QTest::mousePress(&picker,Qt::LeftButton,{},QPoint(830,100));
      QTest::mouseRelease(&picker,Qt::LeftButton,{},QPoint(980,200));
      QTest::keyClick(&picker,Qt::Key_Return);
    });
    QTimer::singleShot(1500,&picker,&QDialog::reject);
    QCOMPARE(picker.pick(true),int(Region::Edit));
    QCOMPARE(picker.selection(),QRect(830,100,150,100));
    auto result=picker.resultImage();
    QCOMPARE(result.pixelColor(69,0),QColor(Qt::blue));
    QCOMPARE(result.pixelColor(70,0),QColor(Qt::red));
  }
  void screenLayout(){
    QRect desktop(-1920,0,3840,1080);
    auto a=Region::viewport({-1920,0,1920,1080},desktop,{3840,1080});
    auto b=Region::viewport({0,0,1920,1080},desktop,{3840,1080});
    QCOMPARE(a.topLeft(),QPointF(0,0));
    QCOMPARE(b.topLeft(),QPointF(-1920,0));
    QCOMPARE((QPointF(60,0)-b.topLeft())-(QPointF(1850,0)-a.topLeft()),QPointF(130,0));
    QVERIFY(Region::viewport(desktop,desktop,{1920,1080}).isEmpty());
  }
  void marqueeAndContext(){
    Mark a{Box,{45,45},{100,100},Qt::blue,4},b{Oval,{130,60},{210,130},Qt::red,5};
    Mark cover{Cover,{60,110},{100,135},Qt::black,3};
    Mark fixed=b;fixed.locked=true;
    c.load({c.doc().image,{a,b,cover,fixed}});
    drag(Move,{23,23},{265,182});
    QCOMPARE(c.selection().size(),2);
    QVERIFY(!c.canUndo());
    QSignalSpy spy(&c,&Canvas::contextRequested);
    QContextMenuEvent e(QContextMenuEvent::Mouse,QPoint(85,85),c.mapToGlobal(QPoint(85,85)));
    QApplication::sendEvent(&c,&e);
    QCOMPARE(spy.count(),1);
    c.nudge({7,8});
    QCOMPARE(c.doc().marks.at(1).a,QPointF(137,68));
    QCOMPARE(c.doc().marks.at(2).a,cover.a);
    c.undo();QCOMPARE(c.doc().marks.at(0).a,a.a);
  }
  void cubicArrow(){
    Mark arrow{Arrow,{45,80},{225,80},Qt::blue,4};arrow.variant=7;
    c.load({c.doc().image,{arrow}});
    c.select(0);
    for(auto grip:{arrow.point(),arrow.secondPoint()}){
      QTest::mousePress(&c,Qt::LeftButton,{},grip.toPoint()+QPoint(15,15));
      QTest::mouseRelease(&c,Qt::LeftButton,{},grip.toPoint()+QPoint(30,28));
    }
    QCOMPARE(c.doc().marks.at(0).point(),arrow.point()+QPointF(15,13));
    QCOMPARE(c.doc().marks.at(0).secondPoint(),arrow.secondPoint()+QPointF(15,13));
    Canvas other;QVERIFY(other.restore(c.project()));
    QCOMPARE(other.renderImage(),c.renderImage());
    c.resetPoint();
    QCOMPARE(c.doc().marks.at(0).point(),arrow.point());
    QCOMPARE(c.doc().marks.at(0).secondPoint(),arrow.secondPoint());
  }
  void movableControls(){
    for(int t:{Arrow,Bubble}){
      Mark m{t,{60,60},{180,60},Qt::blue,3,"Prueba"};
      if(t==Arrow)m.variant=4;else {m.boxSize={120,55};m.fill=Qt::yellow;}
      c.load({c.doc().image,{m}});
      c.select(0);
      auto original=c.renderImage();
      QTest::mousePress(&c,Qt::LeftButton,{},m.point().toPoint()+QPoint(15,15));
      QTest::mouseRelease(&c,Qt::LeftButton,{},QPoint(251,170));
      QVERIFY(c.doc().marks[0].customPoint);
      QCOMPARE(c.doc().marks[0].point(),QPointF(236,155));
      QVERIFY(original!=c.renderImage());
      Canvas other;QVERIFY(other.restore(c.project()));
      QCOMPARE(other.renderImage(),c.renderImage());
      c.nudge({5,-2});
      QCOMPARE(c.doc().marks[0].point(),QPointF(241,153));
      c.undo();c.undo();
      QCOMPARE(c.renderImage(),original);
    }
  }
  void shadowAndRichText(){
    Mark m{Text,{20,25},{},Qt::blue,4,"Guion de radio"};
    m.boxSize={270,72};
    m.rich={QJsonArray{0,5,"Arial",24,true,false,false,4},QJsonArray{5,9,"Arial",16,false,true,true,4}};
    c.load({c.doc().image,{m}});
    c.select(0);
    auto original=c.renderImage();
    Shadow sh;sh.enabled=true;sh.blur=4;sh.offset={9,11};
    c.changeShadow(sh);
    QVERIFY(c.renderImage()!=original);
    Canvas other;QVERIFY(other.restore(c.project()));
    QCOMPARE(other.renderImage(),c.renderImage());
    QCOMPARE(other.doc().marks[0].rich,m.rich);
    c.undo();QCOMPARE(c.renderImage(),original);
    auto style=m.styleData();
    Mark preset{};preset.type=Text;preset.readStyle(style);
    c.select(0);c.applyPreset(preset);
    QCOMPARE(c.doc().marks[0].text,m.text);
    QCOMPARE(c.doc().marks[0].rich.size(),1);
    QCOMPARE(c.doc().marks[0].rich.at(0).toArray().at(1).toInt(),int(m.text.size()));
    c.shadows[Text]={};c.textStyle[Text]={};
  }
  void namedTextStyle(){
    c.use(Text);
    Mark m{Text,{},{},Qt::blue,4};
    m.rich.append(QJsonArray{0,0,"Arial",39,false,true,true,4});
    c.applyPreset(m);
    QTimer::singleShot(20,&c,[]{
      auto d=qobject_cast<QDialog*>(QApplication::activeModalWidget());
      if(!d)return;
      auto ed=d->findChild<QTextEdit*>();
      if(!ed){d->reject();return;}
      ed->insertPlainText("Prueba");
      d->accept();
    });
    QTest::mouseClick(&c,Qt::LeftButton,{},QPoint(120,105));
    QCOMPARE(c.doc().marks.size(),1);
    auto run=c.doc().marks.first().rich.first().toArray();
    QCOMPARE(run.at(3).toInt(),39);
    QVERIFY(run.at(5).toBool());
    c.textStyle[Text]={};
  }
  void richEditor(){
    Mark m{Text,{40,35},{},Qt::blue,5,"Prueba inicial"};
    c.load({c.doc().image,{m}});
    c.select(0);
    QTimer::singleShot(20,&c,[]{
      auto d=qobject_cast<QDialog*>(QApplication::activeModalWidget());
      if(!d)return;
      auto ed=d->findChild<QTextEdit*>();
      if(!ed){d->reject();return;}
      ed->setPlainText("Texto nuevo");
      auto cursor=ed->textCursor();cursor.setPosition(5,QTextCursor::KeepAnchor);
      ed->setTextCursor(cursor);
      d->findChild<QSpinBox*>()->setValue(37);
      d->accept();
    });
    c.editText();
    QCOMPARE(c.doc().marks[0].text,QString("Texto nuevo"));
    auto runs=c.doc().marks[0].rich;
    QVERIFY(runs.size()>=2);
    QCOMPARE(runs.at(0).toArray().at(3).toInt(),37);
    c.undo();QCOMPARE(c.doc().marks.at(0).text,m.text);
  }
  void selectAndTransform(){
    Mark a{Box,{60,60},{100,100},Qt::blue,4},b{Oval,{180,60},{220,100},Qt::red,5};
    c.load({c.doc().image,{a,b}});
    QTest::mouseClick(&c,Qt::LeftButton,{},QPoint(95,95));
    QTest::mouseClick(&c,Qt::LeftButton,Qt::ControlModifier,QPoint(215,95));
    QVERIFY(c.multiple());
    auto original=c.renderImage();
    QTest::mousePress(&c,Qt::LeftButton,{},QPoint(155,49));
    QTest::mouseRelease(&c,Qt::LeftButton,Qt::ShiftModifier,QPoint(201,95));
    QCOMPARE(c.doc().marks[0].angle,90);
    QCOMPARE(c.doc().marks[1].angle,90);
    QCOMPARE(c.doc().marks[0].bounds().center(),QPointF(140,20));
    c.undo();
    QCOMPARE(c.renderImage(),original);
    c.select(0);c.toggleSelection(1);
    QTest::mousePress(&c,Qt::LeftButton,{},QPoint(235,115));
    QTest::mouseRelease(&c,Qt::LeftButton,{},QPoint(315,135));
    QCOMPARE(c.doc().marks[0].bounds(),QRectF(60,60,60,60));
    QCOMPARE(c.doc().marks[1].bounds(),QRectF(240,60,60,60));
    c.duplicate();
    QCOMPARE(c.doc().marks.size(),4);
    c.erase();
    QCOMPARE(c.doc().marks.size(),2);
    c.undo();
    QCOMPARE(c.doc().marks.size(),4);
    c.undo();c.undo();
    QCOMPARE(c.renderImage(),original);
  }
  void smartGuides(){
    Mark a{Box,{30,30},{70,70},Qt::blue,4},b{Oval,{170,100},{210,140},Qt::red,5};
    c.load({c.doc().image,{a,b}});
    drag(Move,{65,65},{75,133});
    QCOMPARE(c.doc().marks[0].a,QPointF(40,100));
    c.undo();
    QTest::mousePress(&c,Qt::LeftButton,{},QPoint(65,65));
    QTest::mouseRelease(&c,Qt::LeftButton,Qt::AltModifier,QPoint(75,133));
    QCOMPARE(c.doc().marks[0].a,QPointF(40,98));
  }
  void styleAndProtection(){
    Mark a{Arrow,{20,25},{80,50},Qt::blue,4},b{Bubble,{110,80},{},Qt::red,3,"Texto"};
    Mark cover{Cover,{300,20},{350,80},Qt::black,3};
    Mark fixed=a; fixed.locked=true;
    c.load({c.doc().image,{a,b,cover,fixed}});
    c.select(0);c.toggleSelection(2);c.toggleSelection(3);
    QVERIFY(!c.multiple());
    a.variant=6;a.color=Qt::green;
    c.applyPreset(a);
    c.select(1);b.variant=4;b.fontPixels=18;b.fill=Qt::yellow;
    c.applyPreset(b);
    Canvas restored;
    QVERIFY(restored.restore(c.project()));
    QCOMPARE(restored.doc().marks[0].variant,6);
    QCOMPARE(restored.doc().marks[1].variant,4);
    QCOMPARE(restored.renderImage(),c.renderImage());
    QCOMPARE(restored.renderImage().pixelColor(320,35),QColor(Qt::black));
    c.undo();c.undo();
    QCOMPARE(c.doc().marks[0].color,QColor(Qt::blue));
    c.defaults[Arrow]=c.defaults[Bubble]=0;
  }
  void paintAndTransform(){
    for(int t:{Box,Oval}){
      c.load({c.doc().image,{}});
      drag(t,{85,85},{225,135});
      c.select(0);
      c.style(Qt::blue,4);
      c.shapeStyle(QColor(255,0,0,128),true);
      QCOMPARE(c.renderImage().pixelColor(140,95),QColor(255,127,127));
      QCOMPARE(c.renderImage().pixelColor(140,70),QColor(Qt::blue));
      c.rotateMark(90);
      auto image=c.renderImage();
      QCOMPARE(image.pixelColor(140,45),QColor(255,127,127));
      QCOMPARE(image.pixelColor(90,95),QColor(Qt::white));
      Canvas loaded;
      QVERIFY(loaded.restore(c.project()));
      QCOMPARE(loaded.renderImage(),image);
      c.shapeStyle(Qt::green,false);
      QVERIFY(!c.doc().marks[0].outline);
      c.undo();
      QCOMPARE(c.renderImage(),image);
    }
  }
  void bubbleSize(){
    Mark bubble{Bubble,{40,30},{},Qt::blue,3,"Dos líneas"};
    bubble.fill=Qt::yellow;
    bubble.boxSize={90,40};
    c.load({c.doc().image,{bubble}});
    c.select(0);
    QTest::mousePress(&c,Qt::LeftButton,{},QPoint(145,85));
    QTest::mouseRelease(&c,Qt::LeftButton,{},QPoint(235,130));
    QCOMPARE(c.doc().marks[0].bounds(),QRectF(40,30,180,85));
    c.rotateMark(-25);
    Canvas restored;
    QVERIFY(restored.restore(c.project()));
    QCOMPARE(restored.renderImage(),c.renderImage());
    c.undo();c.undo();
    QCOMPARE(c.doc().marks[0].boxSize,QSizeF(90,40));
  }
  void resizeObject() {
    drag(Box, {70, 80}, {140, 160});
    c.select(0);
    QTest::mousePress(&c, Qt::LeftButton, {}, QPoint(140, 160));
    QTest::mouseRelease(&c, Qt::LeftButton, {}, QPoint(180, 185));
    QCOMPARE(c.doc().marks.first().bounds().size(), QSizeF(110, 105));
    c.undo();
    QCOMPARE(c.doc().marks.first().bounds().size(), QSizeF(70, 80));
  }
  void marks() {
    for (int t : {Arrow, Oval, Box, Step, Pen, Cover})
      drag(t, {80, 70}, {170, 110});
    QCOMPARE(c.doc().marks.size(), 6);
    QCOMPARE(c.renderImage().pixelColor(100, 80), QColor(Qt::black));
    c.undo();
    QCOMPARE(c.doc().marks.size(), 5);
    c.undo(true);
    QCOMPARE(c.doc().marks.size(), 6);
  }
  void crop() {
    drag(Step, {95, 75}, {95, 75});
    drag(Crop, {265, 165}, {65, 65});
    QCOMPARE(c.doc().image.size(), QSize(200, 100));
    QCOMPARE(c.doc().marks.first().a, QPointF(30, 10));
    c.undo();
    QCOMPARE(c.doc().image.size(), QSize(400, 200));
  }
  void move() {
    drag(Step, {100, 100}, {100, 100});
    drag(Move, {100, 100}, {150, 110});
    QCOMPARE(c.doc().marks.first().a, QPointF(135, 95));
    c.erase();
    QVERIFY(c.doc().marks.isEmpty());
    c.undo();
    QCOMPARE(c.doc().marks.size(), 1);
  }
  void persistence() {
    drag(Arrow, {25, 25}, {220, 160});
    drag(Step, {95, 75}, {95, 75});
    auto bytes = c.project();
    Canvas copy;
    QVERIFY(copy.restore(bytes));
    QCOMPARE(copy.renderImage(), c.renderImage());
    QVERIFY(!copy.restore("{}"));
    QVERIFY(!copy.restore(bytes.left(50)));
    QCOMPARE(copy.doc().marks.size(), 2);
  }
  void branch() {
    drag(Box, {80, 70}, {170, 110});
    c.undo();
    drag(Oval, {20, 25}, {98, 88});
    QVERIFY(!c.canRedo());
  }
  void exportClean() {
    drag(Box, {90, 70}, {130, 120});
    auto image = c.renderImage();
    c.select(-1);
    QCOMPARE(c.renderImage(), image);
    QCOMPARE(c.doc().image.pixelColor(75, 55), QColor(Qt::white));
  }
};
QTEST_MAIN(EditorTest)
#include "editor.moc"
