#pragma once
#include "canvas.h"
#include <memory>
#include <atomic>
#ifdef __GLIBC__
#include <malloc.h>
#endif

inline void returnUnusedMemory(){
#ifdef __GLIBC__
  malloc_trim(0);
#endif
}

// Treat implicit copies in the document and its history as one raster.
// Resolve indices only on the GUI thread so opening the editor can cancel
// pending work without exposing a mutable CanvasSession to the worker.
class Standby final:public QObject {
  struct Slot { int page,mark; };
  struct Job { QImage image; QList<Slot> slotsList; };
  struct Raster {
    QByteArray bytes;
    QList<Slot> positions;
    QSize size;
    QImage::Format format;
    int dx,dy;
    QColorSpace colors;
    QPoint offset;
    QImage unpack() const {
      auto raw=qUncompress(bytes);
      if(raw.size()!=qint64(size.width())*size.height()*4)return {};
      auto owner=new QByteArray(std::move(raw));
      QImage image(reinterpret_cast<uchar*>(owner->data()),size.width(),size.height(),
        size.width()*4,format,[](void *p){delete static_cast<QByteArray*>(p);},owner);
      if(image.isNull()){delete owner;return {};}
      image.setColorSpace(colors);image.setOffset(offset);
      image.setDotsPerMeterX(dx);image.setDotsPerMeterY(dy);
      return image;
    }
  };
  // Only the cancellation token crosses threads. The session, slots and
  // packed buffers remain exclusively on the GUI thread.
  std::atomic<quint64> generation{0};
  QThreadPool pool;
  QList<Raster> packed;
  QList<Job> pending;
  QImage &at(Slot slot){
    auto &page=slot.page==0?data->page:slot.page>0?data->past[slot.page-1]:data->future[-1-slot.page];
    return slot.mark<0?page.image:page.marks[slot.mark].asset;
  }
  void next(){
    if(pending.isEmpty()){returnUnusedMemory();return;}
    auto job=pending.takeFirst();
    pool.start([this,ticket=generation.load(),job=std::move(job)]()mutable{
      if(ticket!=generation.load())return;
      const auto &im=job.image;
      auto bytes=qCompress(im.constBits(),int(im.sizeInBytes()),1);
      // qCompress cannot be interrupted. Drop obsolete data before allocating
      // a compact copy or posting a large result back to a busy event loop.
      if(ticket!=generation.load())return;
      if(bytes.size()>im.sizeInBytes()*3/4)bytes.clear();
      else bytes.squeeze();
      Raster result{std::move(bytes),std::move(job.slotsList),im.size(),im.format(),
        im.dotsPerMeterX(),im.dotsPerMeterY(),im.colorSpace(),im.offset()};
      job.image={};
      QMetaObject::invokeMethod(this,[this,ticket,result=std::move(result)]()mutable{
        if(ticket!=generation.load() || !data)return;
        if(!result.bytes.isEmpty()){
          for(const auto &slot:result.positions)at(slot)={};
          packed.append(std::move(result));
        }
        next();
      },Qt::QueuedConnection);
    });
  }
public:
  std::unique_ptr<CanvasSession> data;
  Standby(){pool.setMaxThreadCount(1);pool.setExpiryTimeout(1000);}
  ~Standby()override{++generation;pool.clear();pool.waitForDone();}
  void store(Canvas &canvas){
    Q_ASSERT(!data);
    ++generation;
    data=std::make_unique<CanvasSession>(std::move(static_cast<CanvasSession&>(canvas)));
    QHash<qint64,int> known;
    auto add=[&](const QImage &im,Slot slot){
      if(im.sizeInBytes()<512*1024 || im.sizeInBytes()>128LL*1024*1024 ||
         im.depth()!=32 || im.devicePixelRatio()!=1 || !im.textKeys().isEmpty() ||
         im.bytesPerLine()!=im.width()*4)return;
      auto key=im.cacheKey();
      if(!known.contains(key)){
        known.insert(key,pending.size());
        pending.append(Job{im,{}});
      }
      pending[known.value(key)].slotsList.append(slot);
    };
    auto visit=[&](const Page &p,int page){
      add(p.image,{page,-1});
      for(int i=0;i<p.marks.size();++i)
        if(!p.marks.at(i).asset.isNull())add(p.marks.at(i).asset,{page,i});
    };
    visit(data->page,0);
    for(int i=0;i<data->past.size();++i)visit(data->past.at(i),i+1);
    for(int i=0;i<data->future.size();++i)visit(data->future.at(i),-1-i);
    if(!pending.isEmpty())next();
  }
  bool compressed()const{return !packed.isEmpty();}
  int rasterCount()const{return int(packed.size());}
  bool restore(Canvas &canvas){
    if(!data)return true;
    ++generation;
    pending.clear();pool.clear();
    while(!packed.isEmpty()){
      const auto &r=packed.constLast();
      auto im=r.unpack();
      if(im.isNull())return false;
      for(const auto &slot:r.positions)at(slot)=im;
      packed.removeLast();
    }
    canvas.resume(std::move(*data));data.reset();
    return true;
  }
};
