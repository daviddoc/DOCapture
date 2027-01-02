// Standalone UI driver. Build with the previous release's updater and resources.
#include "updates.h"
#include "portable.h"
int main(int argc,char **argv){
  QApplication app(argc,argv);
  app.setQuitOnLastWindowClosed(false);
  Portable::configure(true);
  Updates::Manager manager(nullptr);
  manager.blocked=[] { return false; };
  manager.open();
  auto d=qobject_cast<QDialog*>(app.activeWindow());
  if(!d)for(auto w:app.topLevelWidgets())if(auto dialog=qobject_cast<QDialog*>(w))d=dialog;
  if(!d)return 2;
  bool pending=false;
  QTimer poll;
  QObject::connect(&poll,&QTimer::timeout,d,[&]{
    if(auto box=qobject_cast<QMessageBox*>(app.activeModalWidget())){
      if(!box->text().contains("versión "+app.arguments().at(1)+" ")){app.exit(3);return;}
      box->button(QMessageBox::Yes)->click();
      return;
    }
    for(auto button:d->findChildren<QPushButton*>()){
      if(!button->isVisible() || !button->isEnabled())continue;
      if(!pending && button->text()=="Buscar actualizaciones"){
        pending=true;button->click();return;
      }
      if(pending && button->objectName()=="primary"){QTimer::singleShot(0,button,&QPushButton::click);return;}
    }
  });
  QTimer::singleShot(90000,d,[&]{
    for(auto l:d->findChildren<QLabel*>())qWarning()<<l->text();
    app.exit(4);
  });
  poll.start(200);
  return app.exec();
}
