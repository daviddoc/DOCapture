#pragma once
#include <QtWidgets>
class EditorPanels final: public QMainWindow {
  QSettings &settings;
  QDockWidget *rail,*inspector;
  QWidget *properties;
  QDockWidget *dock(QString name,QString id,QWidget *content,Qt::DockWidgetArea side){
    auto d=new QDockWidget(name,this);
    d->setObjectName(id);d->setAccessibleName(name);
    d->setAllowedAreas(Qt::LeftDockWidgetArea|Qt::RightDockWidgetArea);
    d->setFeatures(QDockWidget::DockWidgetMovable|QDockWidget::DockWidgetFloatable);
    auto handle=new QWidget;
    auto layout=new QHBoxLayout(handle);
    layout->setContentsMargins(0,5,0,5);
    auto grip=new QWidget;grip->setFixedSize(24,3);
    grip->setStyleSheet("background:#70829b;border-radius:1px");
    layout->addWidget(grip,0,Qt::AlignCenter);
    handle->setAccessibleName(name);handle->setToolTip(name+" · Arrastra para mover o haz doble clic para separar");
    handle->setCursor(Qt::SizeAllCursor);
    d->setTitleBarWidget(handle);
    d->setWidget(content);addDockWidget(side,d);
    return d;
  }
public:
  EditorPanels(QSettings &cfg,QWidget *tools,QWidget *canvas,QWidget *panel):
      QMainWindow(nullptr,Qt::Widget),settings(cfg),properties(panel){
    setDockOptions(QMainWindow::AnimatedDocks);
    setCentralWidget(canvas);
    rail=dock("Útiles","rail",tools,Qt::LeftDockWidgetArea);
    inspector=dock("Inspector","inspectorDock",panel,Qt::RightDockWidgetArea);
  }
  void widthFromProfile(){
    int minimum=properties->minimumWidth();
    int width=qBound(minimum,settings.value("inspectorWidth").toInt(),qMax(680,minimum));
    if(inspector->isFloating())inspector->resize(width,inspector->height());
    else resizeDocks({inspector},{width},Qt::Horizontal);
  }
  void resetLayout(){
    for(auto d:{rail,inspector}){
      d->setFloating(false);
      addDockWidget(d==rail?Qt::LeftDockWidgetArea:Qt::RightDockWidgetArea,d);
      d->show();
    }
    settings.remove("inspectorWidth");settings.remove("panelState");widthFromProfile();
  }
  void setup(QMenu *view,bool testing){
    if(testing || !restoreState(settings.value("panelState").toByteArray(),1))widthFromProfile();
    for(auto d:{rail,inspector}){
      if(d->isFloating() && !QGuiApplication::screenAt(d->frameGeometry().center()))d->setFloating(false);
      auto action=view->addAction(d==rail?"Separar herramientas":"Separar inspector");
      action->setCheckable(true);action->setChecked(d->isFloating());
      connect(action,&QAction::triggered,d,[d](bool on){d->setFloating(on);d->show();});
      connect(d,&QDockWidget::topLevelChanged,action,&QAction::setChecked);
      d->show();
    }
    view->addAction("Restablecer paneles",this,[this]{resetLayout();});
    view->addAction("Mostrar u ocultar paneles",QKeySequence("F6"),this,[this]{
      bool show=inspector->isHidden()||rail->isHidden();
      rail->setVisible(show);inspector->setVisible(show);
    });
  }
  void remember(){
    settings.setValue("panelState",saveState(1));
    if(properties->width()>=properties->minimumWidth())settings.setValue("inspectorWidth",properties->width());
  }
};
