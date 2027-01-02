#pragma once
#include "canvas.h"
#include <memory>
#include <atomic>
#include <cstring>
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
    QList<quint16> rowIndex;
    QImage unpack() const {
      auto raw=qUncompress(bytes);
      const qsizetype stride=qsizetype(size.width())*4;
      if(!rowIndex.isEmpty()){
        if(rowIndex.size()!=size.height()||raw.size()%stride)return {};
        const auto count=raw.size()/stride;
        // First occurrences are stored in order. When expanding backwards
        // every source row is at or below its destination index.
        raw.resizeForOverwrite(stride*size.height());
        auto bits=raw.data();
        for(int y=size.height()-1;y>=0;--y){
          const int from=rowIndex[y];
          if(from>y || from>=count)return {};
          if(from!=y)std::memcpy(bits+y*stride,bits+from*stride,stride);
        }
      }
      if(raw.size()!=stride*size.height())return {};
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
  QTimer defer;
  // Flat document backgrounds often repeat the same scanline hundreds of
  // times. Bound scratch storage and skip the fast path on detailed images.
  static QByteArray packRows(const QImage &im,QList<quint16> &rowIndex){
    const qsizetype stride=im.bytesPerLine();
    const int limit=qMin<int>(im.height()/8,int((512*1024)/stride));
    if(limit<1||im.height()>32768)return {};
    QList<quint16> index;
    QList<int> originals;
    int recent=-1,previous=-1;
    auto matches=[&](int id,int y){
      return id>=0 && std::memcmp(im.constScanLine(y),im.constScanLine(originals[id]),stride)==0;
    };
    for(int y=0;y<im.height();++y){
      if(!matches(recent,y)){
        if(matches(previous,y))std::swap(recent,previous);
        else{
          if(originals.size()>=limit)return {};
          previous=recent;recent=int(originals.size());
          originals.append(y);
        }
      }
      index.append(quint16(recent));
    }
    QByteArray rows(originals.size()*stride,Qt::Uninitialized);
    for(qsizetype i=0;i<originals.size();++i)
      std::memcpy(rows.data()+i*stride,im.constScanLine(originals[i]),stride);
    rowIndex=std::move(index);
    return qCompress(rows,1);
  }
  // Screen captures with noise or fine textures can take seconds to deflate
  // even when the result is discarded. Only skip if all eight samples agree.
  static bool unlikelyToShrink(const QImage &im){
    constexpr qsizetype chunk=32768;
    if(im.sizeInBytes()<4*1024*1024)return false;
    for(int i=0;i<8;i++){
      const auto offset=(im.sizeInBytes()-chunk)*i/7;
      auto sample=qCompress(im.constBits()+offset,int(chunk),1);
      if(sample.size()<chunk*82/100)return false;
    }
    return true;
  }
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
      QList<quint16> rowIndex;
      auto bytes=packRows(im,rowIndex);
      if(rowIndex.isEmpty() && ticket==generation.load() && !unlikelyToShrink(im) && ticket==generation.load())
        bytes=qCompress(im.constBits(),int(im.sizeInBytes()),1);
      // qCompress cannot be interrupted. Drop obsolete data before allocating
      // a compact copy or posting a large result back to a busy event loop.
      if(ticket!=generation.load())return;
      if(bytes.size()>im.sizeInBytes()*3/4)bytes.clear();
      else bytes.squeeze();
      Raster result{std::move(bytes),std::move(job.slotsList),im.size(),im.format(),
        im.dotsPerMeterX(),im.dotsPerMeterY(),im.colorSpace(),im.offset(),std::move(rowIndex)};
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
  Standby(){
    pool.setMaxThreadCount(1);pool.setExpiryTimeout(1000);
    defer.setSingleShot(true);
    connect(&defer,&QTimer::timeout,this,[this]{if(data&&!pending.isEmpty())next();});
  }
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
    // Give an immediate return to the editor a chance to cancel the whole batch.
    if(!pending.isEmpty())defer.start(120);
  }
  bool compressed()const{return !packed.isEmpty();}
  int rasterCount()const{return int(packed.size());}
  bool restore(Canvas &canvas){
    if(!data)return true;
    ++generation;
    defer.stop();pending.clear();pool.clear();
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
