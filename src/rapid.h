#pragma once
#include <QtMultimedia>
#include <QTimer>
#include <functional>
#include <utility>

// Reuse an explicitly shared source. Process frames only on demand.
class RapidSession final : public QObject {
  QMediaCaptureSession session;
  QScreenCapture screen;
  QVideoSink sink;
  QTimer expiry, watchdog;
  std::function<void(QImage,QString)> pending;
  std::function<void(QString)> ended;
  bool running=false;
public:
  explicit RapidSession(QObject *parent,std::function<void(QString)> notify):
      QObject(parent),ended(std::move(notify)){
    session.setScreenCapture(&screen);
    session.setVideoSink(&sink);
    expiry.setSingleShot(true);
    watchdog.setSingleShot(true);
    connect(&expiry,&QTimer::timeout,this,[this]{stop("Sesión finalizada por inactividad.");});
    connect(&watchdog,&QTimer::timeout,this,[this]{stop("La fuente no ha entregado imagen. Prueba el portal.");});
    connect(&screen,&QScreenCapture::errorOccurred,this,[this](auto,QString error){stop(error);});
    connect(&screen,&QScreenCapture::activeChanged,this,[this](bool on){
      if(!on) stop("Se ha cerrado la fuente compartida.");
    });
    connect(&sink,&QVideoSink::videoFrameChanged,this,[this](const QVideoFrame &frame){
      if(!running || !pending || !frame.isValid()) return;
      auto image=frame.toImage();
      if(image.isNull()) return;
      watchdog.stop();
      expiry.start(15*60*1000);
      auto deliver=std::exchange(pending,nullptr);
      deliver(image,{});
    });
  }
  void request(std::function<void(QImage,QString)> callback){
    if(pending) return callback({},"Ya hay una captura pendiente.");
    pending=std::move(callback);
    expiry.stop();
    watchdog.start(running?8000:120000);
    if(!running){
      running=true;
      screen.start();
    }
  }
  void stop(QString reason){
    if(!running) return;
    running=false;
    expiry.stop();
    watchdog.stop();
    screen.stop();
    auto callback=std::exchange(pending,nullptr);
    ended(reason);
    if(callback) callback({},reason);
  }
};
