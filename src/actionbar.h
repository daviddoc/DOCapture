#pragma once
#include <QtWidgets>

// Each bar contains two action groups separated by a stretch. If the
// natural widths no longer fit, place the second group on the next line.
class ActionBar final : public QHBoxLayout {
  struct Metrics {
    int left=0, right=0, height=0;
  };
  Metrics measure() const {
    Metrics m;
    bool second=false;
    for(int i=0;i<count();++i){
      auto item=itemAt(i);
      if(item->spacerItem()){ second=true; continue; }
      if(item->isEmpty()) continue;
      auto size=item->sizeHint().expandedTo(item->minimumSize());
      int &w=second?m.right:m.left;
      if(w) w+=spacing();
      w+=size.width();
      m.height=qMax(m.height,size.height());
    }
    return m;
  }
  bool wraps(const Metrics &m,int w) const {
    return m.left+m.right+spacing()>w;
  }
public:
  ActionBar(){setContentsMargins(0,0,0,0);setSpacing(6);}
  bool hasHeightForWidth() const override { return true; }
  int heightForWidth(int w) const override {
    auto m=measure();
    return wraps(m,w)?2*m.height+spacing():m.height;
  }
  int minimumHeightForWidth(int w) const override { return heightForWidth(w); }
  QSize minimumSize() const override {
    auto m=measure();
    return {qMax(m.left,m.right),m.height};
  }
  QSize maximumSize() const override {
    return {QLAYOUTSIZE_MAX,2*measure().height+spacing()};
  }
  void setGeometry(const QRect &r) override {
    QLayout::setGeometry(r);
    auto m=measure();
    int x=r.left(),y=r.top();
    for(int i=0;i<count();++i){
      auto item=itemAt(i);
      if(item->spacerItem()){
        x=r.left()+qMax(0,r.width()-m.right);
        if(wraps(m,r.width())) y+=m.height+spacing();
        continue;
      }
      if(item->isEmpty()) continue;
      auto size=item->sizeHint().expandedTo(item->minimumSize());
      item->setGeometry({x,y+(m.height-size.height())/2,size.width(),size.height()});
      x+=size.width()+spacing();
    }
  }
};
