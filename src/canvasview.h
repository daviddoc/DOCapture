#pragma once
#include <cmath>
#include "canvas.h"

// Keep navigation independent of editing tools and the document history.
class CanvasView final: public QScrollArea {
  Canvas *sheet;
  bool space=false, moving=false;
  QPoint anchor, start;
  QCursor previous;
  void releasePan(){
    if(space || moving) sheet->setCursor(previous);
    space=moving=false;
  }
  QPoint offset() const {return {horizontalScrollBar()->value(),verticalScrollBar()->value()};}
  void scrollTo(QPoint p){
    horizontalScrollBar()->setValue(p.x());
    verticalScrollBar()->setValue(p.y());
  }
  void updateLabel(){
    if(onZoom)onZoom(sheet->doc().image.isNull()?0.:sheet->viewScale());
  }
  bool eventFilter(QObject *watched,QEvent *event) override {
    if(watched!=sheet)return QScrollArea::eventFilter(watched,event);
    switch(event->type()){
    case QEvent::Resize:updateLabel();break;
    case QEvent::FocusOut:case QEvent::Hide:case QEvent::WindowDeactivate:
      releasePan();break;
    case QEvent::KeyPress:case QEvent::KeyRelease:{
      auto k=static_cast<QKeyEvent*>(event);
      if(k->key()!=Qt::Key_Space || sheet->inGesture())break;
      if(!k->isAutoRepeat()){
        if(event->type()==QEvent::KeyRelease && !space)return true;
        if(event->type()==QEvent::KeyRelease){space=false;if(!moving)sheet->setCursor(previous);}
        else if(!space && !moving){space=true;previous=sheet->cursor();sheet->setCursor(Qt::OpenHandCursor);}
      }
      return true;
    }
    case QEvent::MouseButtonPress:{
      auto m=static_cast<QMouseEvent*>(event);
      if(space && m->button()==Qt::LeftButton){
        moving=true;anchor=m->globalPosition().toPoint();start=offset();
        sheet->setCursor(Qt::ClosedHandCursor);return true;
      }
      break;
    }
    case QEvent::MouseMove:
      if(moving)scrollTo(start+anchor-static_cast<QMouseEvent*>(event)->globalPosition().toPoint());
      if(space || moving)return true;
      break;
    case QEvent::MouseButtonRelease:
      if(moving && static_cast<QMouseEvent*>(event)->button()==Qt::LeftButton){
        moving=false;sheet->setCursor(space?QCursor(Qt::OpenHandCursor):previous);return true;
      }
      break;
    case QEvent::Wheel:{
      auto w=static_cast<QWheelEvent*>(event);
      int delta=w->angleDelta().y();
      if(!delta)delta=w->pixelDelta().y();
      if(!delta)break;
      if(w->modifiers()&Qt::ControlModifier){
        scale(std::pow(1.25,qBound(-4.,delta/120.,4.)),w->position()-offset());
        w->accept();return true;
      }
      if(w->modifiers()&Qt::ShiftModifier){
        scrollTo(offset()-QPoint(delta,0));w->accept();return true;
      }
      break;
    }
    default:break;
    }
    return QScrollArea::eventFilter(watched,event);
  }
public:
  std::function<void(double)> onZoom;
  explicit CanvasView(Canvas *c):sheet(c){
    setWidgetResizable(true);setWidget(c);c->installEventFilter(this);
    c->setAccessibleName("Lienzo de edición");
    c->setAccessibleDescription("Ctrl y rueda para ampliar. Espacio y arrastre para desplazarse.");
    connect(c,&Canvas::changed,this,[this]{sheet->updateViewSize();updateLabel();});
  }
  void scale(double factor){scale(factor,viewport()->rect().center());}
  void scale(double factor,QPointF at){
    if(sheet->doc().image.isNull() || sheet->inGesture() || moving)return;
    const auto relative=(at+offset()-QPointF(sheet->width()/2.,sheet->height()/2.))/sheet->viewScale();
    sheet->adjust(factor);updateLabel();
    if(factor==0){scrollTo({});return;}
    auto center=QPointF(sheet->width()/2.,sheet->height()/2.);
    scrollTo((center+relative*sheet->viewScale()-at).toPoint());
  }
};
