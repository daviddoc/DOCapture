#pragma once
#include <QtWidgets>

namespace Workspace {
// Icons use a shared 24-unit grid for both workspaces.
enum Icon { Capture, Video, Screen, Camera, Audio, Draw, Output, Profiles };
inline QIcon icon(int kind, bool active=false){
  QPixmap pix(48,48);
  pix.fill(Qt::transparent);
  QPainter p(&pix);
  p.scale(2,2);
  p.setRenderHint(QPainter::Antialiasing);
  p.setPen(QPen(qApp->property("lightTheme").toBool()?QColor("#16477c"):(active?QColor("#88bfff"):QColor("#b7c8df")),1.7,
                Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
  switch(kind){
  case Capture:
    for(int i=0;i<4;i++){
      p.drawPolyline(QPolygon{{3,9},{3,3},{9,3}});
      p.translate(24,0);p.rotate(90);
    }
    p.drawEllipse(9,9,6,6);break;
  case Video:
    p.drawRoundedRect(2,6,13,12,2,2);
    p.drawPolyline(QPolygon{{15,10},{22,6},{22,18},{15,14}});break;
  case Screen:
    p.drawRoundedRect(2,4,20,13,2,2);p.drawLine(12,17,12,21);p.drawLine(7,21,17,21);break;
  case Camera:
    p.drawEllipse(5,2,14,14);p.drawEllipse(9,6,6,6);
    p.drawLine(12,16,12,20);p.drawLine(5,20,19,20);break;
  case Audio:
    for(int i=0;i<5;i++){
      int h=QList<int>{3,7,10,5,2}.at(i);
      p.drawLine(4+i*4,12-h,4+i*4,12+h);
    }
    break;
  case Draw:
    p.drawPolygon(QPolygon{{3,21},{4,16},{17,3},{21,7},{8,20}});
    p.drawLine(14,6,18,10);break;
  case Output:
    p.drawPolyline(QPolygon{{3,14},{3,20},{21,20},{21,14}});
    p.drawLine(12,3,12,15);p.drawPolyline(QPolygon{{7,10},{12,15},{17,10}});break;
  case Profiles:
    p.drawRoundedRect(3,3,18,18,2,2);p.drawLine(3,9,21,9);
    p.drawLine(9,9,9,21);break;
  }
  p.end();
  return QIcon(pix);
}
inline QWidget *navigation(bool studio, std::function<void()> change) {
  auto panel=new QWidget;
  panel->setObjectName("workspace");
  auto row=new QHBoxLayout(panel);
  row->setContentsMargins(0,0,0,0);
  row->setSpacing(1);
  for(int i=0;i<2;++i){
    bool active=i==int(studio);
    auto label=i?"Studio":"Captura";
    auto b=new QPushButton(icon(i,active),label);
    b->setAccessibleName(label);
    b->setObjectName("space");
    b->setProperty("workspaceIcon",int(i?Video:Capture));
    b->setAutoDefault(false);
    b->setCheckable(active);
    b->setChecked(active);
    b->setIconSize(QSize(18,18));
    b->setToolTip(i?"Grabación de tutoriales · Ctrl+Mayús+R":"Editor de capturas");
    if(active) b->setAttribute(Qt::WA_TransparentForMouseEvents);
    if(active) b->setFocusPolicy(Qt::NoFocus);
    else QObject::connect(b,&QPushButton::clicked,panel,change);
    row->addWidget(b);
  }
  return panel;
}
}
