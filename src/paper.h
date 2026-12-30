#pragma once
#include <QtWidgets>
#include <atomic>
#include <functional>
namespace Paper {
enum Mode { Original, Document, Gray, Binary, Board };
struct Options {
  Mode mode=Document;
  int light=0,contrast=0,clean=100;
  bool trim=false;
};
QPolygonF full();
bool valid(const QPolygonF &corners);
QPolygonF detect(const QImage &im);
QImage prepare(const QImage &im,const QPolygonF &corners,const Options &opt,
               const std::atomic_bool *cancel=nullptr);
QImage edit(QWidget *parent,const QImage &source,bool layers,
            std::function<bool(const QImage&)> exportCopy);
}
