#pragma once
#include <QtWidgets>
class EditorPanels final: public QMainWindow {
  QSettings &settings;
  QDockWidget *rail,*inspector;
  QWidget *properties;
  QAction *automatic=nullptr;
  bool focusMode=false,folded=false,manualOpen=true,queued=false;
  int lastWidth=0;
  void scheduleFit(){
    if(queued)return;
    queued=true;
    QTimer::singleShot(0,this,[this]{queued=false;fitInspector();});
  }
  void fitInspector(){
    if(!automatic || !isVisible() || focusMode)return;
    // Include the hidden dock's previous width. Separate thresholds prevent
    // repeated folding when a splitter or a scrollbar changes by a few pixels.
    if(!inspector->isHidden() && !inspector->isFloating())
      lastWidth=qMax(properties->minimumWidth(),inspector->width());
    const int available=inspector->isHidden()?
      centralWidget()->width()-qMax(lastWidth,properties->minimumWidth())-
        style()->pixelMetric(QStyle::PM_DockWidgetSeparatorExtent):
      centralWidget()->width();
    if(automatic->isChecked()){
      if(inspector->isFloating())folded=false;
      else if(!folded && available<420)folded=true;
      else if(folded && available>=460)folded=false;
    }
    const bool show=automatic->isChecked()?!folded:manualOpen;
    if(inspector->isHidden()==show)inspector->setVisible(show);
  }
  bool eventFilter(QObject *watched,QEvent *event) override {
    if(event->type()==QEvent::Resize || event->type()==QEvent::Show)scheduleFit();
    return QMainWindow::eventFilter(watched,event);
  }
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
  void focusTools(){
    if(focusMode){
      focusMode=false;
      inspector->setVisible(automatic && automatic->isChecked()?!folded:manualOpen);
      scheduleFit();
    }
    rail->show();
    if(rail->isFloating()){rail->raise();rail->activateWindow();}
    QAbstractButton *first=nullptr;
    for(auto button:rail->widget()->findChildren<QAbstractButton*>()){
      if(!button->isVisibleTo(rail) || !button->isEnabled() ||
         !(button->focusPolicy() & Qt::TabFocus) ||
         (button->objectName()!="family" && button->objectName()!="tool"))continue;
      if(!first)first=button;
      if(button->isChecked()){first=button;break;}
    }
    if(first){
      first->setFocus(Qt::ShortcutFocusReason);
      if(auto scroll=qobject_cast<QScrollArea*>(rail->widget()))scroll->ensureWidgetVisible(first);
    }
  }
  void setInspector(bool visible){
    if(visible && focusMode){focusMode=false;rail->show();}
    if(automatic)automatic->setChecked(false);
    manualOpen=visible;
    inspector->setVisible(visible);
    if(visible){inspector->raise();if(inspector->isFloating())inspector->activateWindow();}
  }
  void bindInspector(QPushButton *button){
    button->setCheckable(true);
    button->setChecked(!inspector->isHidden());
    button->setToolTip("Mostrar u ocultar el inspector · F8 abre las propiedades");
    button->setAccessibleName("Inspector de propiedades");
    connect(button,&QPushButton::clicked,this,[this](bool show){setInspector(show);});
    connect(inspector,&QDockWidget::visibilityChanged,button,[button](bool show){button->setChecked(show);});
  }
  void widthFromProfile(){
    int minimum=properties->minimumWidth();
    int width=qBound(minimum,settings.value("inspectorWidth").toInt(),qMax(680,minimum));
    lastWidth=width;
    if(inspector->isFloating())inspector->resize(width,inspector->height());
    else resizeDocks({inspector},{width},Qt::Horizontal);
  }
  void resetLayout(){
    focusMode=false;folded=false;manualOpen=true;
    if(automatic)automatic->setChecked(true);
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
      connect(action,&QAction::triggered,this,[this,d](bool on){
        if(focusMode){focusMode=false;rail->show();}
        d->setFloating(on);
        if(d==inspector)manualOpen=true;
        d->show();scheduleFit();
      });
      connect(d,&QDockWidget::topLevelChanged,action,&QAction::setChecked);
      d->show();
    }
    automatic=view->addAction("Ajustar inspector al espacio disponible");
    automatic->setObjectName("autoInspector");automatic->setCheckable(true);automatic->setChecked(true);
    connect(automatic,&QAction::toggled,this,[this](bool enabled){
      if(enabled){folded=false;scheduleFit();}
      else manualOpen=!inspector->isHidden();
    });
    centralWidget()->installEventFilter(this);
    connect(inspector,&QDockWidget::topLevelChanged,this,[this]{scheduleFit();});
    scheduleFit();
    view->addAction("Restablecer paneles",this,[this]{resetLayout();});
    view->addAction("Mostrar u ocultar paneles",QKeySequence("F6"),this,[this]{
      focusMode=!focusMode;
      rail->setVisible(!focusMode);
      inspector->setVisible(!focusMode && (automatic->isChecked()?!folded:manualOpen));
      if(!focusMode)scheduleFit();
    });
  }
  void remember(){
    settings.setValue("panelState",saveState(1));
    if(!inspector->isHidden() && properties->width()>=properties->minimumWidth())
      settings.setValue("inspectorWidth",properties->width());
  }
};
