#include "editor.h"
#include <algorithm>
#include <QtTest>
int main(int argc,char **argv){
  QApplication app(argc,argv);
  if(app.platformName()!="offscreen")return 2;
  QTemporaryDir tmp;
  if(!tmp.isValid())return 3;
  qputenv("XDG_CONFIG_HOME",tmp.path().toUtf8());
  prepareEditor();Editor editor(true);editor.show();QTest::qWait(50);
  auto c=editor.findChild<Canvas*>();
  QImage bg(1600,900,QImage::Format_RGB32);bg.fill(Qt::white);
  for(int n:{20,200,1000}){
    Page page{bg,{}};
    for(int i=0;i<n;++i){
      QPointF pt((i%40)*38+10,(i/40)*33+10);
      page.marks.append({Step,pt,pt,Qt::blue,3});
    }
    c->load(page);QTest::qWait(80);
    QList<qint64> times;
    for(int j=0;j<8;++j){
      QElapsedTimer clock;clock.start();
      for(int i=0;i<100;++i)c->select((i*37+j)%n);
      if(j)times<<clock.nsecsElapsed();
      app.processEvents();
    }
    std::sort(times.begin(),times.end());qInfo()<<n<<"marks, 100 selections median ms"<<times[3]/1e6;
    if(n==200 && qEnvironmentVariableIsSet("DOCAPTURE_UI_PREVIEW"))editor.grab().save("selection.png");
  }
}
