#pragma once
#include <QtWidgets>
namespace Dialogs {
inline void size(QDialog &d, int w, int h) {
  d.setWindowFlag(Qt::WindowMaximizeButtonHint);
  d.resize(QSize(w,h).boundedTo(d.screen()->availableGeometry().size()*.92));
}
inline QLabel *label(QString text, QString id="hint") {
  auto l=new QLabel;
  l->setTextFormat(Qt::PlainText);
  l->setText(text);
  l->setWordWrap(true);
  l->setObjectName(id);
  return l;
}
inline QVBoxLayout *root(QDialog &d,QString name,int w,int h){
  d.setWindowTitle("DOCapture · "+name);
  size(d,w,h);
  auto col=new QVBoxLayout(&d);
  col->setContentsMargins(16,14,16,14);
  col->setSpacing(12);
  col->addWidget(label(name,"heading"));
  return col;
}
inline QVBoxLayout *scroll(QScrollArea *area){
  area->setFrameShape(QFrame::NoFrame);
  area->setWidgetResizable(true);
  auto page=new QWidget;
  area->setWidget(page);
  auto col=new QVBoxLayout(page);
  col->setContentsMargins(2,2,10,4);
  col->setSpacing(10);
  return col;
}
inline QVBoxLayout *page(QTabWidget *tabs,QString name){
  auto area=new QScrollArea;
  auto col=scroll(area);
  col->setContentsMargins(10,12,12,6);
  tabs->addTab(area,name);
  return col;
}
inline QFormLayout *form(QVBoxLayout *col){
  auto f=new QFormLayout;
  f->setRowWrapPolicy(QFormLayout::WrapLongRows);
  f->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
  f->setVerticalSpacing(10);
  f->setHorizontalSpacing(16);
  f->setLabelAlignment(Qt::AlignLeft|Qt::AlignVCenter);
  col->addLayout(f);
  return f;
}
inline QDialogButtonBox *footer(QDialog &d,QVBoxLayout *root,QString verb,bool accept=true){
  auto buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
  auto ok=buttons->button(QDialogButtonBox::Ok);
  ok->setText(verb);
  ok->setObjectName("primary");
  ok->setDefault(true);
  buttons->button(QDialogButtonBox::Cancel)->setText("Cancelar");
  root->addWidget(buttons);
  if(accept) QObject::connect(buttons,&QDialogButtonBox::accepted,&d,&QDialog::accept);
  QObject::connect(buttons,&QDialogButtonBox::rejected,&d,&QDialog::reject);
  return buttons;
}
class Preview : public QWidget {
  QImage image;
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.fillRect(rect(),QColor("#10161f"));
    if(image.isNull()) return;
    QRect target(QPoint(),image.size().scaled(size()-QSize(20,20),Qt::KeepAspectRatio));
    target.moveCenter(rect().center());
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.drawImage(target,image);
  }
public:
  Preview(){setMinimumSize(120,100);setAccessibleName("Vista previa");}
  void display(const QImage &im){image=im;update();}
};
inline QHBoxLayout *slider(QSpinBox &value,QString name) {
  auto row=new QHBoxLayout;
  auto control=new QSlider(Qt::Horizontal);
  control->setRange(value.minimum(),value.maximum());
  control->setValue(value.value());
  value.setAccessibleName(name);
  control->setAccessibleName(name);
  row->addWidget(control,1);
  row->addWidget(&value);
  QObject::connect(control,&QSlider::valueChanged,&value,&QSpinBox::setValue);
  QObject::connect(&value,&QSpinBox::valueChanged,control,&QSlider::setValue);
  return row;
}
// Calls back after layout, coalescing rapid size changes.
class Resize : public QObject {
  QTimer timer;
  bool eventFilter(QObject*,QEvent *e) override {
    if(e->type()==QEvent::Resize) timer.start(50);
    return false;
  }
public:
  Resize(QWidget *target,QObject *owner,std::function<void()> fn):QObject(owner){
    timer.setSingleShot(true);
    connect(&timer,&QTimer::timeout,owner,fn);
    target->installEventFilter(this);
  }
};
}
