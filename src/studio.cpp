#include "portable.h"
#include "studio.h"
#include "workspace.h"
#include "tutorial.h"
#include "mixer.h"
#include <QtMultimedia>
#include <cmath>
namespace Studio {
QRect cropRect(QSize size, QRectF region) {
  if (size.isEmpty())
    return {};
  QRect page(QPoint(), size);
  if (region.isNull())
    return page;
  return QRectF(region.x() * size.width(), region.y() * size.height(),
                region.width() * size.width(), region.height() * size.height())
      .normalized()
      .toAlignedRect()
      .intersected(page);
}
QRectF cameraBox(QSizeF target, int shape, int corner, int percent, QPointF position) {
  if(target.isEmpty()) return {};
  const double unit=qMin(target.width(),target.height());
  const double h=unit*qBound(12,percent,40)/100.;
  const double w=h*(shape==2?16./9:1);
  const double dx=target.width()-w, dy=target.height()-h, margin=unit*.035;
  if(position.x()>=0 && position.y()>=0)
    return {dx*qMin(1.,position.x()),dy*qMin(1.,position.y()),w,h};
  return {corner%2?dx-margin:margin,corner<2?dy-margin:margin,w,h};
}
QImage compose(const QImage &screen, const QImage &camera, QRectF region,
               QSize output, int shape, int corner, int percent, bool mirror, QPointF position) {
  auto source = cropRect(screen.size(), region);
  if (source.isEmpty() || output.isEmpty())
    return {};
  QImage result(output, QImage::Format_RGB32);
  result.fill(Qt::black);
  QPainter p(&result);
  p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
  auto target = source.size().scaled(output, Qt::KeepAspectRatio);
  QPoint offset((output.width() - target.width()) / 2,
                (output.height() - target.height()) / 2);
  p.drawImage(QRect(offset, target), screen, source);
  if (!camera.isNull()) {
    double unit = qMin(target.width(), target.height());
    auto box=cameraBox(target,shape,corner,percent,position).translated(offset);
    QPainterPath clip;
    if (!shape)
      clip.addEllipse(box);
    else
      clip.addRect(box);
    auto scaled = QSizeF(camera.size())
                      .scaled(box.size(), Qt::KeepAspectRatioByExpanding);
    QRectF frame(QPointF(), scaled);
    frame.moveCenter(box.center());
    p.save();
    p.setClipPath(clip);
    if (mirror) {
      p.translate(2 * box.center().x(), 0);
      p.scale(-1, 1);
    }
    p.drawImage(frame, camera);
    p.restore();
    p.setPen(QPen(Qt::white, qMax(1., unit * .004)));
    p.drawPath(clip);
  }
  return result;
}
class Preview : public QLabel {
  QPointF anchor, grabOffset;
  int cameraDrag=0;
  QRectF resizeStart;
  QRectF displayRect() const {
    auto size=pixmap().size();
    return QRectF((width()-size.width())/2,(height()-size.height())/2,size.width(),size.height());
  }
  QRectF box() const {
    auto r=displayRect();
    return cameraBox(r.size(),shape,corner,percent,position).translated(r.topLeft());
  }
  int cameraHit(QPointF p) const {
    if(!adjustCamera || selectable || pixmap().isNull()) return 0;
    auto b=box();
    if(QLineF(p,b.bottomRight()).length()<=11) return 2;
    return b.contains(p)?1:0;
  }
  bool drawing = false;
  QPointF rel(QPointF p) {
    auto s = pixmap().size();
    return {qBound(0., (p.x() - (width() - s.width()) / 2) / qMax(1, s.width()),
                   1.),
            qBound(0.,
                   (p.y() - (height() - s.height()) / 2) / qMax(1, s.height()),
                   1.)};
  }
  void leaveEvent(QEvent *) override {
    fx.point({-1,-1},false);
    writing=false;
  }
  void mousePressEvent(QMouseEvent *e) override {
    if(e->button()==Qt::LeftButton && (cameraDrag=cameraHit(e->position()))){
      grabOffset=e->position()-box().topLeft();
      anchor=e->position();
      initialPercent=percent;
      resizeStart=box().translated(-displayRect().topLeft());
      return;
    }
    if(interactive && !selectable && e->button()==Qt::LeftButton) {
      auto pos=rel(e->position());
      fx.point(pos,true);
      if(pen){
        if(fx.ink().size()>=500) fx.ink().removeFirst();
        fx.ink().append(Tutorial::Mark{fx.color,QPolygonF()});
        fx.ink().last().points<<pos;
        writing=true;
      }
      return;
    }
    if (!selectable || pixmap().isNull() || e->button() != Qt::LeftButton)
      return;
    drawing = true;
    anchor = rel(e->position());
    region = {};
    update();
  }
  void mouseMoveEvent(QMouseEvent *e) override {
    if(adjustCamera && !selectable){
      auto point=e->position();
      int h=cameraDrag?cameraDrag:cameraHit(point);
      setCursor(h==2?Qt::SizeFDiagCursor:h?Qt::SizeAllCursor:Qt::ArrowCursor);
      if(cameraDrag){
        auto r=displayRect(), b=box();
        if(cameraDrag==1){
          auto q=point-r.topLeft()-grabOffset;
          position={qBound(0.,q.x()/qMax(1.,r.width()-b.width()),1.),
                    qBound(0.,q.y()/qMax(1.,r.height()-b.height()),1.)};
        }else{
          auto delta=point-anchor;
          double amount=qAbs(delta.x())>qAbs(delta.y())?delta.x()/(shape==2?16./9:1):delta.y();
          percent=qBound(12,initialPercent+qRound(100*amount/qMax(1.,qMin(r.width(),r.height()))),40);
        }
        if(cameraDrag==2){
          auto next=box();
          position={qBound(0.,resizeStart.x()/qMax(1.,r.width()-next.width()),1.),
                    qBound(0.,resizeStart.y()/qMax(1.,r.height()-next.height()),1.)};
        }
        if(adjusted) adjusted();
        update();
        return;
      }
    }
    if(interactive && !selectable) {
      auto pos=rel(e->position());
      fx.point(pos,e->buttons().testFlag(Qt::LeftButton));
      if(writing && !fx.ink().isEmpty() && fx.ink().last().points.size()<10000)
        fx.ink().last().points<<pos;
    }
    if (drawing) {
      region = QRectF(anchor, rel(e->position())).normalized();
      update();
    }
  }
  void mouseReleaseEvent(QMouseEvent *e) override {
    if(cameraDrag){mouseMoveEvent(e);cameraDrag=0;return;}
    writing=false;
    if(interactive) fx.point(rel(e->position()),false);
    if (!drawing)
      return;
    mouseMoveEvent(e);
    drawing = false;
    if (region.width() < .03 || region.height() < .03)
      region = {};
    update();
  }
  void paintEvent(QPaintEvent *e) override {
    if(!summary.isEmpty()){
      QPainter painter(this);
      painter.fillRect(rect(),QColor("#10161f"));
      painter.setRenderHint(QPainter::Antialiasing);
      auto center=rect().center();
      auto pos=center-QPoint(0,20);
      if(height()>200){
        Workspace::icon(summary.first()=="Solo audio"?Workspace::Audio:Workspace::Screen,true)
          .paint(&painter,QRect(pos.x()-24,pos.y()-64,48,48));
      }
      for(int i=0;i<summary.size();i++){
        auto f=font();
        f.setPixelSize(i?14:18);
        f.setBold(i==0);
        painter.setFont(f);
        painter.setPen(QColor(i?"#a8b8cb":"#f0f5ff"));
        auto text=painter.fontMetrics().elidedText(summary.at(i),Qt::ElideMiddle,width()-24);
        painter.drawText(QRect(0,pos.y()+i*27,width(),26),Qt::AlignCenter,text);
      }
      return;
    }
    QLabel::paintEvent(e);
    if(adjustCamera && !selectable && !pixmap().isNull()){
      QPainter painter(this);
      painter.setRenderHint(QPainter::Antialiasing);
      painter.setPen(QPen(QColor("#60a5fa"),1.5));
      painter.drawRect(box());
      painter.setBrush(Qt::white);
      painter.drawEllipse(box().bottomRight(),5,5);
    }
    if (region.isEmpty() || !selectable)
      return;
    auto s = pixmap().size();
    QPainter p(this);
    p.translate((width() - s.width()) / 2, (height() - s.height()) / 2);
    QRectF r(region.x() * s.width(), region.y() * s.height(),
             region.width() * s.width(), region.height() * s.height());
    QPainterPath mask;
    mask.addRect(QRectF(QPointF(), s));
    mask.addRect(r);
    p.fillPath(mask, QColor(0, 0, 0, 140));
    p.setPen(QPen(QColor("#60a5fa"), 2));
    p.drawRect(r);
  }

public:
  QStringList summary;
  Tutorial fx;
  bool adjustCamera=false;
  int shape=0,corner=1,percent=23,initialPercent=23;
  QPointF position{-1,-1};
  std::function<void()> adjusted;
  bool interactive=false, pen=false, writing=false;
  bool selectable = false;
  QRectF region;
  Preview() {
    setMouseTracking(true);
    setFocusPolicy(Qt::ClickFocus);
    setAlignment(Qt::AlignCenter);
    setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    setMinimumSize(210, 135);
    setWordWrap(true);
    setStyleSheet("background:#10151d;border:0");
  }
};
class Encoder {
public:
  QMediaCaptureSession session;
  QMediaRecorder recorder;
  QVideoFrameInput input;
  QAudioBufferInput audio;
  int fps = 0, frames = 0;
  qint64 lastSlot = -1;
  Encoder() {
    session.setVideoFrameInput(&input);
    session.setRecorder(&recorder);
  }
  void start(QString path, QSize size, int rate, bool sound = false) {
    fps = rate;
    frames = 0;
    lastSlot = -1;
    session.setAudioBufferInput(sound ? &audio : nullptr);
    QMediaFormat format(path.endsWith(".webm", Qt::CaseInsensitive)
                            ? QMediaFormat::WebM
                            : QMediaFormat::MPEG4);
    if (path.endsWith(".webm", Qt::CaseInsensitive))
      format.setVideoCodec(QMediaFormat::VideoCodec::VP8);
    else if (format.supportedVideoCodecs(QMediaFormat::Encode)
                 .contains(QMediaFormat::VideoCodec::H264))
      format.setVideoCodec(QMediaFormat::VideoCodec::H264);
    recorder.setMediaFormat(format);
    recorder.setVideoResolution(size);
    recorder.setVideoFrameRate(fps);
    recorder.setQuality(QMediaRecorder::HighQuality);
    recorder.setOutputLocation(QUrl::fromLocalFile(path));
    recorder.record();
  }
  void push(const QImage &image, qint64 us) {
    QVideoFrame frame(image);
    const qint64 slot = (us * fps + 500000) / 1000000;
    if (slot <= lastSlot)
      return;
    frame.setStartTime(slot * 1000000 / fps);
    frame.setStreamFrameRate(fps);
    frame.setEndTime((slot + 1) * 1000000 / fps);

    if (input.sendVideoFrame(frame)) {
      lastSlot = slot;
      ++frames;
    }
  }
  void release() { session.setAudioBufferInput(nullptr); }
};
int check(QString path) {
  if (path.isEmpty() || QFile::exists(path))
    return 1;
  Encoder encoder;
  QTimer timer;
  QEventLoop loop;
  QElapsedTimer clock;
  int audioBlocks = 0;
  QObject::connect(&encoder.recorder, &QMediaRecorder::errorOccurred, &loop,
                   [&](auto, QString s) {
                     qWarning() << s;
                     loop.exit(2);
                   });
  QObject::connect(&encoder.recorder, &QMediaRecorder::recorderStateChanged,
                   &loop, [&](auto state) {
                     if (state == QMediaRecorder::StoppedState)
                       loop.exit(encoder.frames >= 8 ? 0 : 3);
                   });
  QObject::connect(&timer, &QTimer::timeout, &loop, [&] {
    auto ms = clock.elapsed();
    while (audioBlocks * 20 + 20 <= ms) {
      QByteArray pcm(3840, 0);
      for (int k = 0; k < 960; k++) {
        qint16 sample = qRound(2400 * std::sin((audioBlocks * 960 + k) *
                                               6.283185307 * 440 / 48000));
        memcpy(pcm.data() + 4 * k, &sample, 2);
        memcpy(pcm.data() + 4 * k + 2, &sample, 2);
      }
      if (!encoder.audio.sendAudioBuffer(
              QAudioBuffer(pcm, stereo(), audioBlocks * 20000)))
        break;
      ++audioBlocks;
    }
    if (ms >= 1800) {
      timer.stop();
      encoder.recorder.stop();
      return;
    }
    QImage page(640, 360, QImage::Format_RGB32);
    page.fill(QColor("#19334a"));
    QPainter p(&page);
    p.setPen(Qt::white);
    p.setFont(QFont("Sans Serif", 22));
    p.drawText(38, 95, "DOCapture Studio");
    p.fillRect(38, 150, ms / 4, 14, QColor("#60a5fa"));
    p.end();
    QImage cam(180, 120, QImage::Format_RGB32);
    cam.fill(QColor("#179c8d"));
    encoder.push(compose(page, cam, {}, page.size(), 0, 1, 25, false),
                 ms * 1000);
  });
  QTimer::singleShot(15000, &loop, [&] { loop.exit(4); });
  QTimer::singleShot(0, &loop, [&] {
    clock.start();
    timer.start(66);
    encoder.start(path, {640, 360}, 15, true);
  });
  int rc = loop.exec();
  qInfo() << "Studio" << encoder.frames << "frames" << rc;
  if (rc)
    return rc;
  QFile recorded(path);
  if (!recorded.open(QIODevice::ReadOnly) || audioBlocks < 40)
    return 5;
  auto bytes = recorded.readAll();
  return bytes.contains("soun") && bytes.contains("vide") ? 0 : 6;
}
class Panel : public QDialog {
  enum Stage { Idle, Previewing, Countdown, Recording, Paused, Finishing };
  Stage stage = Idle;
  QMediaCaptureSession grab, web;
  QScreenCapture screen;
  QWindowCapture window;
  QCamera camera;
  QVideoSink display, face;
  QVideoFrame latest, webFrame;
  Encoder encoder;
  Mixer mixer;
  QTimer timer, pump, flushTimer;
  QElapsedTimer flushing;
  QElapsedTimer clock;
  qint64 elapsed = 0, previous = -1;
  int delay = 0, rate = 0;
  bool failed = false;
  QSize sizeOut, before, sourceSize;
  QString output, error;
  QWidget body, mixPanel;
  QWidget *nav=nullptr;
  QList<QPushButton*> sources;
  QLabel counter{"00:00"};
  QPushButton compact{"Barra"},annotate{"Anotar"},micToggle{"Silenciar voz"},webToggle{"Ocultar cámara"},
      applyCrop{"Aplicar recorte"},clearCrop{"Restablecer encuadre"};
  bool cameraPageActive=false, cameraOff=false, quick=false, wasMaximized=false;
  void setCompact(bool small) {
    if(small==body.isHidden()) return;
    if(small){
      wasMaximized=isMaximized();
      before=size();
      if(wasMaximized) showNormal();
    }
    body.setVisible(!small);
    mixPanel.setVisible(!small);
    nav->setVisible(!small && (stage==Idle || stage==Previewing));
    annotate.setVisible(small && !soundOnly && stage!=Finishing);
    status.setVisible(!small);
    compact.setText(small?"Ampliar":"Barra");
    setWindowFlag(Qt::WindowStaysOnTopHint,small);
    layout()->activate();
    if(small) resize(minimumSizeHint());
    else resize(before);
    if(!small && wasMaximized) showMaximized(); else show();
  }
  void resizeEvent(QResizeEvent *e) override {
    QDialog::resizeEvent(e);
    for(auto b:sources) b->setText(width()<990?QString():b->accessibleName());
  }
  QCheckBox computer{"Sonido del equipo"},
      split{"Guardar pistas WAV separadas"}, only{"Solo audio · WAV"};
  QProgressBar meterVoice, meterSystem;
  QSlider voiceVolume{Qt::Horizontal}, systemVolume{Qt::Horizontal};
  QCheckBox muteVoice{"Silenciar voz"}, muteSystem{"Silenciar equipo"};
  QLabel voiceLevel, systemLevel;
  bool soundOnly = false;
  int meterTick = 0;
  void audioTick() {
    if (stage == Idle || stage == Finishing)
      return;
    auto issue = mixer.poll();
    if (!issue.isEmpty())
      return fail(issue);
    if(stage==Paused)mixer.discard();
    if (++meterTick >= 5) {
      meterTick = 0;
      auto updateLevel = [](Track &track, QProgressBar &meter) {
        int db = track.peak
                     ? qMax(-60, qRound(20 * std::log10(track.peak / 32768.)))
                     : -60;
        meter.setValue(db + 60);
        meter.setFormat(db <= -60 ? "—" : QString::number(db) + " dB");
        meter.setStyleSheet(db >= -1
                                ? "QProgressBar::chunk{background:#ff756d}"
                                : "QProgressBar::chunk{background:#60a5fa}");
        track.peak = 0;
      };
      updateLevel(mixer.voice, meterVoice);
      updateLevel(mixer.system, meterSystem);
    }
    if (stage == Recording &&
        !mixer.render(qMax<qint64>(0, elapsed + clock.elapsed() - 40),
                      soundOnly ? nullptr : &encoder.audio))
      fail("Error al guardar el audio. Comprueba el espacio disponible y el "
           "codificador.");
  }
  void syncMute() {
    mixer.voice.muted = mute.isChecked() || muteVoice.isChecked();
    mixer.system.muted = mute.isChecked() || muteSystem.isChecked();
    if (mixer.voice.muted)
      mixer.voice.clear();
    if (mixer.system.muted)
      mixer.system.clear();
  }

  Preview preview;
  QLabel status{"Elige las fuentes, comprueba la vista previa y pulsa Grabar."};

  QComboBox source, audio, cam, shape, corner, scale, fps, format;
  QSpinBox countdown, percent;
  QCheckBox mirror{"Espejo"}, crop{"Recortar · arrastra en la vista previa"};
  QPushButton start{"Vista previa"}, record{"Grabar"}, pause{"Pausar"},
      stop{"Detener"}, mute{"Silenciar todo"}, play{"Abrir archivo"};
  QList<QPointer<QScreen>> screens;
  QList<QCapturableWindow> windows;
  QList<QCameraDevice> cameras;
  QList<QAudioDevice> devices;
  bool portal = QGuiApplication::platformName().startsWith("wayland");
  bool usingWindow = false;
  QCheckBox live{"Anotar"}, halo{"Halo"}, clicks{"Clics"}, zoom{"Lupa ×2"},
            board{"Pizarra"}, pen{"Lápiz"}, gate{"Reducir ruido en pausas"},
            duck{"Bajar equipo al hablar"};
  QComboBox colors, preset;
  QSpinBox radius;
  QPushButton undoInk{"Deshacer"}, clean{"Limpiar"}, showCaption{"Mostrar 2,5 s"},
              savePreset{"Guardar perfil"}, loadPreset{"Cargar perfil"};
  QLineEdit caption;
  qint64 lastView=-100;
  void profile(bool save) {
    auto dir=Portable::config();
    QSettings cfg(dir+"/studio.ini",QSettings::IniFormat);
    cfg.beginGroup(QString::number(preset.currentIndex()));
    if(!save && !cfg.contains("v")) {
      status.setText("Perfil vacío.");
      return;
    }
    if(save){
      cfg.setValue("v",2);
      cfg.setValue("position",preview.position);
    }
    auto item=[&](QString key,int value){
      if(save) cfg.setValue(key,value);
      return cfg.value(key,value).toInt();
    };
    int index=0;
    for(auto c:{&shape,&corner,&scale,&fps,&format,&colors})
      c->setCurrentIndex(qBound(0,item("menu"+QString::number(index++),c->currentIndex()),c->count()-1));
    for(auto c:{&mirror,&live,&halo,&clicks,&zoom,&split,&gate,&duck,&only})
      c->setChecked(item("flag"+QString::number(index++),c->isChecked())!=0);
    if(!save) preview.position=corner.currentIndex()==4?
      cfg.value("position",QPointF(.5,.5)).toPointF():QPointF(-1,-1);
    radius.setValue(item("halo",radius.value()));
    percent.setValue(item("size",percent.value()));
    countdown.setValue(item("delay",countdown.value()));
    voiceVolume.setValue(item("voice",voiceVolume.value()));
    systemVolume.setValue(item("system",systemVolume.value()));
    cfg.sync();
    status.setText(cfg.status()!=QSettings::NoError ? "Error de acceso al perfil." :
      save ? "Perfil guardado sin dispositivos ni contenido." : "Perfil cargado. Revisa las fuentes antes de grabar.");
  }
  void refresh() {
    bool video=!only.isChecked();
    bool edit=video && live.isChecked();
    live.setEnabled(video && stage!=Finishing && stage!=Countdown);
    for(auto b:{&gate,&duck,&split}) b->setEnabled(stage==Idle);
    savePreset.setEnabled(stage==Idle);
    loadPreset.setEnabled(stage==Idle);
    preset.setEnabled(stage==Idle);
    for(auto b:{&halo,&clicks,&zoom}) b->setEnabled(video);
    board.setEnabled(edit);
    pen.setEnabled(edit);
    preview.interactive=edit && (stage==Previewing || stage==Recording);
    if(!edit) { board.setChecked(false); pen.setChecked(false); }
    bool idle = stage == Idle, checking = stage == Previewing,
         running = stage == Recording || stage == Paused;
    setProperty("canReturn",idle || checking);
    nav->setVisible((idle || checking) && !body.isHidden());
    QStringList summary;
    if(idle){
      QStringList inputs;
      if(audio.currentIndex()>0) inputs<<"Micrófono";
      if(computer.isChecked()) inputs<<"Equipo";
      if(inputs.isEmpty()) inputs<<"Sin audio";
      if(video && cam.currentIndex()>0) inputs<<"Cámara";
      summary << (video?source.currentText():QString("Solo audio"))
              << (video?format.currentText()+"   ·   "+scale.currentText()+"   ·   "+fps.currentText()+" fps":QString("WAV   ·   48 kHz"))
              << inputs.join("   ·   ");
    }
    if(preview.summary!=summary){preview.summary=summary;preview.update();}
    bool webcam=video && cam.currentIndex()>0;
    if(idle) start.setText(video?"Vista previa":"Comprobar audio");
    for(auto b:{&cam,&source,&scale,&fps,&format}) b->setEnabled(idle && video);
    audio.setEnabled(idle);
    computer.setEnabled(idle);
    countdown.setEnabled(idle);
    for(auto b:{&shape,&corner}) b->setEnabled(webcam);
    mirror.setEnabled(webcam);
    percent.setEnabled(webcam);
    preview.shape=shape.currentIndex();
    preview.corner=corner.currentIndex();
    preview.percent=percent.value();
    preview.adjustCamera=webcam && !cameraOff && cameraPageActive &&
        !board.isChecked() && (checking || stage==Recording) && webFrame.isValid();
    for(auto b:{&undoInk,&clean}) b->setEnabled(edit);
    start.setVisible(idle);
    record.setVisible(checking);
    pause.setVisible(running);
    stop.setVisible(!idle);
    mute.setVisible(running && mixer.enabled() && computer.isChecked());
    micToggle.setVisible(running && audio.currentIndex()>0);
    micToggle.setEnabled(!mute.isChecked());
    annotate.setVisible(body.isHidden() && !soundOnly && running);

    compact.setVisible(running || stage==Countdown);
    webToggle.setVisible(webcam && (checking || running));
    webToggle.setText(cameraOff?"Activar cámara":"Ocultar cámara");
    nav->setEnabled(idle || checking);
    applyCrop.setVisible(checking && crop.isChecked());
    clearCrop.setVisible(checking && !crop.isChecked() && !preview.region.isEmpty());
    play.setVisible(idle && !failed && encoder.frames>0 && QFileInfo(output).size()>0);
    voiceVolume.setEnabled(audio.currentIndex()>0);
    muteVoice.setEnabled(audio.currentIndex()>0);
    systemVolume.setEnabled(computer.isChecked());
    muteSystem.setEnabled(computer.isChecked());
    counter.setVisible(!idle && !checking);
    only.setEnabled(idle);
    start.setEnabled(idle);
    record.setEnabled(
        checking && (soundOnly || (latest.isValid() && (!cam.currentIndex() || cameraOff ||
                                                        webFrame.isValid()))));
    stop.setText(checking?"Cerrar vista previa":stage==Countdown?"Cancelar":"Detener");
    stop.setEnabled(!idle && stage != Finishing);
    pause.setEnabled(running);
    pause.setText(stage == Paused ? "Reanudar" : "Pausar");
    mute.setEnabled(running && mixer.enabled());
    play.setEnabled(idle && !failed && encoder.frames > 0 &&
                    QFileInfo(output).size() > 0);
    crop.setEnabled(checking && !soundOnly);
    preview.selectable = checking && crop.isChecked();
    if(!preview.adjustCamera || preview.selectable)
      preview.setCursor(preview.selectable ? Qt::CrossCursor : Qt::ArrowCursor);
    if(body.isHidden() && running){layout()->activate();resize(minimumSizeHint());}
  }
  void reject() override {
    if(stage==Previewing) finish();
    if (stage != Idle) {
      finish();
      return;
    }
    QDialog::reject();
  }
  void reset() {
    stage = Idle;
    flushTimer.stop();
    quick=false;
    cameraOff=false;
    pump.stop();
    if (!mixer.stop()) {
      failed = true;
      error = "No se pudo finalizar el archivo WAV.";
    }
    meterVoice.setValue(0);
    meterSystem.setValue(0);
    meterVoice.setFormat("—");
    meterSystem.setFormat("—");
    timer.stop();
    screen.stop();
    window.stop();
    camera.stop();
    encoder.release();
    latest = {};
    webFrame = {};
    preview.clear();
    preview.setText("Esperando imagen…");
    preview.fx.strokes.clear();
    preview.fx.boardStrokes.clear();
    preview.fx.badge.invalidate();
    preview.fx.flash.invalidate();
    preview.fx.point({-1,-1},false);
    board.setChecked(false);
    preview.region = {};
    crop.setChecked(false);
    mute.setChecked(false);
    mute.setText("Silenciar todo");
    if (body.isHidden()) setCompact(false);
    if (failed)
      status.setText("Error · " + error);
    else if (encoder.frames && QFileInfo(output).size() > (soundOnly?44:0))
      status.setText("Guardado en " + output);
    else
      status.setText("Sesión finalizada sin grabación.");
    refresh();
  }
  void finish() {
    if (stage == Finishing || stage == Idle)
      return;
    if (stage == Recording && !failed && mixer.enabled()) {
      auto issue = mixer.poll();
      if (!issue.isEmpty() ||
          !mixer.render(elapsed + clock.elapsed(),
                        soundOnly ? nullptr : &encoder.audio,true)) {
        failed = true;
        error = "No se pudo completar el audio.";
      }
    }
    pump.stop();
    stage = Finishing;
    timer.stop();
    refresh();
    status.setText("Finalizando el archivo…");
    flushing.start();
    flushRecording();
  }
  void flushRecording(){
    if(stage!=Finishing)return;
    if(!soundOnly && !failed && !mixer.drain(&encoder.audio)){
      if(flushing.elapsed()<3000 && encoder.recorder.recorderState()!=QMediaRecorder::StoppedState){
        if(encoder.recorder.recorderState()==QMediaRecorder::PausedState)encoder.recorder.record();
        flushTimer.start(15);
        return;
      }
      failed=true;
      error="El codificador no aceptó el final del audio. Revisa la grabación.";
    }
    if(encoder.recorder.recorderState()==QMediaRecorder::StoppedState)reset();
    else encoder.recorder.stop();
  }
  void fail(QString reason) {
    if (stage == Idle)
      return;
    failed = true;
    error = reason;
    if (stage != Finishing)
      finish();
  }
  bool cameraAvailable() const {
    const auto selected=cameras.value(cam.currentIndex()-1);
    return !selected.isNull() && QMediaDevices::videoInputs().contains(selected);
  }
  void beginPreview() {
    failed = false;
    output.clear();
    encoder.frames = 0;
    soundOnly = only.isChecked();
    stage = Previewing;
    status.setText("Esperando permiso y fotogramas…");
    refresh();
    QAudioDevice device;
    if(!soundOnly && cam.currentIndex()!=0 && !cameraAvailable())
      return fail("La cámara ya no está disponible. Elige otra o selecciona Sin cámara.");
    if (audio.currentIndex()!=0) {
      device = devices.value(audio.currentIndex() - 1);
      if (device.isNull() || !QMediaDevices::audioInputs().contains(device))
        return fail("La entrada de voz ya no está disponible.");
    }
    if (soundOnly && device.isNull() && !computer.isChecked())
      return fail("Selecciona una entrada de voz o el sonido del equipo.");
    mixer.dynamics.gate=gate.isChecked();
    mixer.dynamics.duck=duck.isChecked();
    auto issue = mixer.start(device, computer.isChecked());
    if (!issue.isEmpty())
      return fail(issue);
    if (mixer.enabled())
      pump.start(10);
    if (soundOnly) {
      preview.setText("Solo audio · Comprueba los niveles antes de grabar");
      status.setText("Comprueba los niveles y pulsa Grabar. Escucha local desactivada.");
      refresh();
      tryQuick();
      return;
    }
    int idx = source.currentIndex();
    usingWindow = idx >= screens.size();
    if (portal)
      usingWindow = false;
    if (cam.currentIndex()) {
      camera.setCameraDevice(cameras.at(cam.currentIndex() - 1));
      camera.start();
      if (stage != Previewing)
        return;
    }
    if (usingWindow) {
      auto item = windows.value(idx - screens.size());
      if (!item.isValid())
        return fail("La ventana ya no está disponible.");
      grab.setScreenCapture(nullptr);
      grab.setWindowCapture(&window);
      window.setWindow(item);
      window.start();
    } else {
      if (!portal && (idx < 0 || !screens.at(idx)))
        return fail("La pantalla ya no está disponible.");
      grab.setWindowCapture(nullptr);
      grab.setScreenCapture(&screen);
      if (!portal)
        screen.setScreen(screens.at(idx));
      screen.start();
    }
    if (stage == Previewing)
      timer.start(100);
  }
  QImage render(QSize size, bool selecting) {
    auto image = latest.toImage();
    if (image.isNull())
      return {};
    if (selecting)
      return image.scaled(size, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    auto &fx=preview.fx;
    fx.halo=halo.isChecked();
    fx.clicks=clicks.isChecked();
    fx.zoom=zoom.isChecked();
    fx.radius=radius.value();
    if(!live.isChecked()) {
      QPointF pos(-1,-1);
      bool pressed=false;
      if(!portal && !usingWindow && (fx.halo || fx.clicks || fx.zoom)){
        auto monitor=screens.value(source.currentIndex());
        if(monitor){
          auto g=monitor->geometry();
          auto cursor=QCursor::pos();
          if(g.contains(cursor)){
            auto local=cursor-g.topLeft();
            auto r=cropRect(image.size(),preview.region);
            if(!r.isEmpty()){
              QPointF pt((local.x()*double(image.width())/g.width()-r.x())/r.width(),
                         (local.y()*double(image.height())/g.height()-r.y())/r.height());
              if(QRectF(0,0,1,1).contains(pt)) pos=pt;
            }
          }
          if(fx.clicks) pressed=primaryPressed();
        }
      }
      fx.point(pos,pressed);
    }
    if(stage==Previewing) size=cropRect(image.size(),preview.region).size().scaled(size,Qt::KeepAspectRatio);
    auto result=compose(image, cameraOff?QImage():webFrame.toImage(), preview.region, size,
                   shape.currentIndex(), corner.currentIndex(), percent.value(),
                   mirror.isChecked(),preview.position);
    fx.paint(result);
    return result;
  }
  void tryQuick(){
    if(!quick || !record.isEnabled()) return;
    quick=false;
    QTimer::singleShot(0,this,[this]{if(stage==Previewing) prepare();});
  }
  void prepare() {
    if (stage != Previewing || (!soundOnly && !latest.isValid()))
      return;
    if (crop.isChecked() && preview.region.isEmpty()) {
      status.setText("Arrastra un rectángulo o desactiva el recorte.");
      return;
    }
    QString ext = soundOnly ? "wav" : format.currentText().toLower();
    auto folder =
        QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
    if (!QDir(folder).exists())
      folder = QDir::homePath();
    auto path = QFileDialog::getSaveFileName(
        this, "Grabar en un archivo nuevo",
        QDir(folder).filePath(
            "Tutorial-" +
            QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss") + "." +
            ext),
        "Grabación (*." + ext + ")", nullptr,
        QFileDialog::DontConfirmOverwrite);
    if (path.isEmpty() || stage != Previewing)
      return;
    if (!path.endsWith("." + ext, Qt::CaseInsensitive))
      path += "." + ext;
    if (QFileInfo::exists(path)) {
      QMessageBox::information(
          this, "Studio",
          "Elige un nombre nuevo para conservar el archivo existente.");
      return;
    }
    output = path;
    rate = fps.currentText().toInt();
    delay = countdown.value();
    if (!soundOnly) {
      auto src = cropRect(latest.size(), preview.region).size();
      if (src.width() < 16 || src.height() < 16)
        return fail("Selecciona una región más grande.");
      int maxEdge = scale.currentData().toInt();
      if (qMax(src.width(), src.height()) > maxEdge)
        src.scale(maxEdge, maxEdge, Qt::KeepAspectRatio);
      sizeOut = QSize(src.width() & ~1, src.height() & ~1);
      if (qMin(sizeOut.width(), sizeOut.height()) < 16)
        return fail("La región es demasiado estrecha.");
      sourceSize = latest.size();
    }
    stage = Countdown;
    refresh();
    clock.start();
    counter.setText(QString::number(delay)+" s");
    lastView=-100;
    if(!live.isChecked() || soundOnly){
      setCompact(true);
    }
    timer.start(50);
  }
  void tick() {
    if (stage == Previewing) {
      if (!latest.isValid())
        return;
      auto img = render(preview.size(), crop.isChecked());
      if (img.isNull())
        return;
      preview.setPixmap(QPixmap::fromImage(img));
      status.setText(
          cam.currentIndex() && !cameraOff && !webFrame.isValid() ? "Esperando cámara…"
          : crop.isChecked()
              ? "Marca la región. La cámara se añade al recorte al grabar."
              : "Pulsa Grabar para elegir el archivo. La cámara activa se incluirá en el vídeo.");
      refresh();
      tryQuick();
      return;
    }
    if (!preview.region.isEmpty() && sourceSize != latest.size())
      return fail("Cambió la resolución. Vuelve a seleccionar la región.");
    if (stage == Countdown) {
      auto left = delay - clock.elapsed() / 1000;
      if (left > 0) {
        counter.setText(QString::number(left)+" s");
        status.setText(
            QString("Grabación en %1 s · Puedes minimizar esta ventana.")
                .arg(left));
        return;
      }
      if (QFileInfo::exists(output))
        return fail("Ya existe el archivo de destino.");
      if (!mixer.begin(output, split.isChecked(), soundOnly))
        return fail("No se pudo crear el WAV. Comprueba si ya existe una pista "
                    "con ese nombre y elige otro.");
      stage = Recording;
      elapsed = 0;
      previous = -1;
      clock.restart();
      timer.start(qMax(1, 1000 / rate));
      if (!soundOnly)
        encoder.start(output, sizeOut, rate, mixer.enabled());
      else
        encoder.frames = 1;
      if (stage != Recording)
        return;
      refresh();
    }
    if (stage != Recording)
      return;
    auto ms = elapsed + clock.elapsed();
    if (ms / 1000 != previous) {
      previous = ms / 1000;
      counter.setText(QString("%1:%2").arg(ms/60000,2,10,QChar('0')).arg(ms/1000%60,2,10,QChar('0')));
      status.setText(QString("Grabando   %1:%2   ·   %3 × %4")
                         .arg(previous / 60, 2, 10, QChar('0'))
                         .arg(previous % 60, 2, 10, QChar('0'))
                         .arg(sizeOut.width())
                         .arg(sizeOut.height()));
    }
    if (soundOnly) {
      status.setText(QString("Audio   %1:%2   ·   WAV 48 kHz")
                         .arg(ms / 60000, 2, 10, QChar('0'))
                         .arg(ms / 1000 % 60, 2, 10, QChar('0')));
      return;
    }
    auto img = render(sizeOut, false);
    if (img.isNull())
      return fail("Se perdió la imagen.");
    if(!body.isHidden() && ms-lastView>=66 && !isMinimized()){
      preview.setPixmap(QPixmap::fromImage(img.scaled(preview.size(),Qt::KeepAspectRatio,Qt::FastTransformation)));
      lastView=ms;
    }
    encoder.push(img, ms * 1000);
    if (!encoder.frames && ms > 5000)
      fail("El codificador no acepta fotogramas. Prueba otro formato.");
  }

public:
  friend int checkInterface();
  void beginQuick(){
    if(stage!=Idle && stage!=Previewing) return;
    quick=true;
    if(stage==Idle) beginPreview();
    else tryQuick();
  }
  Panel() {
    setObjectName("studio");
    setWindowTitle("DOCapture Studio · Grabación");
    setWindowFlag(Qt::WindowMinimizeButtonHint);
    setWindowFlag(Qt::WindowMaximizeButtonHint);
    resize(QSize(1170,735).boundedTo(QWidget::screen()->availableGeometry().size()));
    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins(10,9,10,10);
    layout->setSpacing(9);
    auto bar=new QHBoxLayout;
    layout->addLayout(bar);
    nav=Workspace::navigation(true,[this]{if(stage==Previewing)finish();if(stage==Idle)reject();});
    bar->addStretch();
    counter.setObjectName("clock");
    bar->addWidget(&counter);
    start.setObjectName("primary");
    start.setToolTip("Comprueba las fuentes antes de grabar. La prueba no crea un archivo.");
    record.setToolTip("Elige dónde guardar y comienza la grabación.");
    compact.setToolTip("Alternar entre el panel completo y la barra compacta.");
    annotate.setToolTip("Mostrar u ocultar los controles de anotación.");
    pause.setToolTip("Pausar o reanudar la grabación actual.");
    stop.setToolTip("Finalizar la vista previa o la grabación.");
    status.setAccessibleName("Estado de la grabación");
    record.setObjectName("record");
    start.setFocus(Qt::OtherFocusReason);
    stop.setObjectName("stop");
    mute.setCheckable(true);
    for(auto button:{&play,&start,&record,&pause,&micToggle,&mute,&webToggle,&annotate,&stop,&compact}){
      button->setAutoDefault(false);button->setMinimumHeight(38);
      bar->addWidget(button);
    }
    bar->addSpacing(8);
    bar->addWidget(nav);
    layout->addWidget(&body,1);
    auto row=new QHBoxLayout(&body);
    row->setContentsMargins(0,0,0,0);
    row->setSpacing(10);
    auto rail=new QVBoxLayout;
    rail->setSpacing(4);
    row->addLayout(rail);
    auto group=new QButtonGroup(this);
    auto pages=new QStackedWidget;
    pages->setObjectName("properties");
    auto page=[&](QString label,int kind){
      auto button=new QPushButton(Workspace::icon(kind),label);
      button->setAccessibleName(label);
      const auto key=QString("Alt+%1").arg(sources.size()+1);
      button->setToolTip(label+" · "+key);
      auto shortcut=new QShortcut(QKeySequence(key),button);
      connect(shortcut,&QShortcut::activated,button,[button]{
        if(button->isVisible() && button->isEnabled()){
          button->click();button->setFocus(Qt::ShortcutFocusReason);
        }
      });
      button->setAutoDefault(false);
      button->setCheckable(true);
      button->setIconSize({20,20});
      button->setObjectName("source");
      // Let the window shrink before resizeEvent hides the source names.
      button->setMinimumWidth(44);
      rail->addWidget(button);
      group->addButton(button,pages->count());
      sources<<button;
      auto scroll=new QScrollArea;
      scroll->setWidgetResizable(true);
      auto panel=new QWidget;
      auto col=new QVBoxLayout(panel);
      col->setContentsMargins(12,10,12,10);
      col->setSpacing(10);
      auto heading=new QLabel(label);
      heading->setToolTip(label+" · "+key);
      scroll->setAccessibleName(label);
      heading->setObjectName("heading");
      col->addWidget(heading);
      scroll->setWidget(panel);
      pages->addWidget(scroll);
      return col;
    };
    auto screenPage=page("Pantalla",Workspace::Screen);
    auto cameraPage=page("Cámara",Workspace::Camera);
    auto audioPage=page("Audio",Workspace::Audio);
    auto tutorial=page("Anotar",Workspace::Draw);
    auto exportPage=page("Salida",Workspace::Output);
    rail->addStretch();
    auto profiles=page("Perfiles",Workspace::Profiles);
    sources.first()->setChecked(true);
    connect(group,&QButtonGroup::idClicked,pages,&QStackedWidget::setCurrentIndex);
    connect(pages,&QStackedWidget::currentChanged,this,[this](int i){
      cameraPageActive=i==1;
      refresh();
    });
    row->addWidget(&preview,1);
    row->addWidget(pages);
    pages->setFixedWidth(qBound(270,fontMetrics().horizontalAdvance("Guardar pistas WAV separadas")+74,430));
    auto hint=[](QVBoxLayout *col,QString text){
      auto note=new QLabel(text);
      note->setObjectName("hint");
      note->setWordWrap(true);
      col->addWidget(note);
    };
    auto field=[](QVBoxLayout *col,QString name,QWidget *input){
      auto caption=new QLabel(name);
      caption->setBuddy(input);
      input->setAccessibleName(name);
      col->addWidget(caption);
      col->addWidget(input);
    };
    for(auto c:{&source,&cam,&audio,&corner,&shape,&scale,&fps,&format,&colors,&preset}){
      c->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
      c->setMinimumContentsLength(6);
      c->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
      connect(c,&QComboBox::currentTextChanged,c,[c](QString text){c->setToolTip(text);});
    }
    field(screenPage,"Fuente",&source);
    crop.setText("Recortar una región");
    screenPage->addWidget(&crop);
    screenPage->addWidget(&applyCrop);
    screenPage->addWidget(&clearCrop);
    hint(screenPage,portal?"Al iniciar la vista previa, elige una pantalla o ventana en el selector del sistema.":"Elige un monitor o una ventana e inicia la vista previa.");
    hint(screenPage,"Para evitar el efecto espejo, coloca Studio fuera de la zona grabada.");
    screenPage->addStretch();
    field(cameraPage,"Dispositivo",&cam);
    field(cameraPage,"Forma",&shape);
    field(cameraPage,"Posición",&corner);
    field(cameraPage,"Tamaño",&percent);
    cameraPage->addWidget(&mirror);
    hint(cameraPage,"Arrastra la cámara en la vista previa. Usa el tirador inferior para ajustar el tamaño.");
    cameraPage->addStretch();
    field(audioPage,"Micrófono",&audio);
    for(auto c:{&computer,&only,&split,&gate,&duck}) audioPage->addWidget(c);
    hint(audioPage,"Comprueba ambos niveles en el mezclador antes de grabar.");
    audioPage->addStretch();
    field(exportPage,"Formato de vídeo",&format);
    field(exportPage,"Lado máximo",&scale);
    field(exportPage,"Fotogramas por segundo",&fps);
    field(exportPage,"Cuenta atrás",&countdown);
    hint(exportPage,"Al pulsar Grabar podrás elegir el nombre y la carpeta de destino.");
    exportPage->addStretch();
    for(auto b:{&live,&pen,&board,&halo,&clicks,&zoom}) tutorial->addWidget(b);
    live.setText("Anotar en la vista previa");
    colors.addItems({"Ámbar","Rojo","Turquesa","Blanco","Azul"});
    radius.setRange(12,80);
    radius.setValue(32);
    radius.setPrefix("Halo  ");
    radius.setSuffix(" px");
    tutorial->addWidget(&colors);
    tutorial->addWidget(&radius);
    auto inkBar=new QHBoxLayout;
    tutorial->addLayout(inkBar);
    inkBar->addWidget(&undoInk);
    inkBar->addWidget(&clean);
    caption.setPlaceholderText("Atajo o rótulo");
    caption.setMaxLength(60);
    tutorial->addWidget(&caption);
    tutorial->addWidget(&showCaption);
    hint(tutorial,"Activa Anotar para señalar sobre la vista previa. La pizarra cubre también la cámara.");
    tutorial->addStretch();
    preset.addItems({"Perfil 1","Perfil 2","Perfil 3"});
    for(auto button:{&applyCrop,&clearCrop}) button->setAutoDefault(false);
    profiles->addWidget(&preset);
    profiles->addWidget(&loadPreset);
    profiles->addWidget(&savePreset);
    hint(profiles,"Los perfiles conservan la composición y los ajustes de grabación. Elige las fuentes en cada sesión.");
    profiles->addStretch();
    preview.setObjectName("studioPreview");
    preview.setText("Esperando imagen…");
    connect(&showCaption,&QPushButton::clicked,this,[this]{
      preview.fx.caption=caption.text().trimmed();
      preview.fx.badge.start();
      preview.setFocus();
    });
    connect(&caption,&QLineEdit::returnPressed,&showCaption,&QPushButton::click);
    connect(&undoInk,&QPushButton::clicked,this,[this]{
      auto &ink=preview.fx.ink();
      if(!ink.isEmpty()) ink.removeLast();
    });
    connect(&clean,&QPushButton::clicked,this,[this]{preview.fx.ink().clear();});
    connect(&board,&QCheckBox::toggled,this,[this](bool on){preview.fx.board=on;refresh();});
    connect(&pen,&QCheckBox::toggled,this,[this](bool on){preview.pen=on;});
    connect(&colors,&QComboBox::currentIndexChanged,this,[this](int i){
      if(i>=0) preview.fx.color=QColor(QStringList{"#ffc233","#ff505c","#16d9b8","#ffffff","#389aff"}.at(i));
    });
    connect(&savePreset,&QPushButton::clicked,this,[this]{profile(true);});
    connect(&loadPreset,&QPushButton::clicked,this,[this]{profile(false);});
    for(auto b:{&savePreset,&loadPreset,&undoInk,&clean,&showCaption}) b->setAutoDefault(false);
    for(auto b:{&live,&only}) connect(b,&QCheckBox::toggled,this,[this]{refresh();});

    if (portal)
      source.addItem("Selector del sistema · Wayland");
    else {
      for (auto s : qApp->screens()) {
        screens << s;
        source.addItem(QString("Monitor %1 · %2 × %3 %4")
                           .arg(screens.size())
                           .arg(s->size().width())
                           .arg(s->size().height())
                           .arg(s->name()));
      }
      for (auto item : QWindowCapture::capturableWindows())
        if (item.isValid() && !item.description().isEmpty()) {
          windows << item;
          source.addItem("Ventana · " + item.description());
        }
    }
    audio.addItem("Sin micrófono");
    devices = QMediaDevices::audioInputs();
    for (auto dev : devices)
      audio.addItem(dev.description());
    cam.addItem("Sin cámara");
    cameras = QMediaDevices::videoInputs();
    for (auto dev : cameras)
      cam.addItem(dev.description());
    shape.addItems({"Círculo", "Cuadrado", "Rectángulo"});
    corner.addItems({"Inferior izquierda", "Inferior derecha",
                     "Superior izquierda", "Superior derecha"});
    corner.setCurrentIndex(1);
    percent.setRange(12, 40);
    percent.setSuffix(" %");
    percent.setValue(23);
    scale.addItem("1280 px", 1280);
    scale.addItem("1920 px", 1920);
    scale.addItem("2560 px", 2560);
    scale.addItem("3840 px", 3840);
    scale.setCurrentIndex(1);
    fps.addItems({"15", "24", "30", "60"});
    fps.setCurrentIndex(2);
    format.addItems({"MP4", "WebM"});
    countdown.setRange(0, 15);
    countdown.setSuffix(" s");
    countdown.setValue(3);
    corner.addItem("Libre");
    connect(&corner,&QComboBox::activated,this,[this](int i){
      preview.position=i==4?QPointF(.5,.5):QPointF(-1,-1);
      refresh();
    });
    preview.adjusted=[this]{
      if(preview.position.x()>=0) corner.setCurrentIndex(4);
      percent.setValue(preview.percent);
    };
    connect(&applyCrop,&QPushButton::clicked,this,[this]{
      if(preview.region.isEmpty()){status.setText("Dibuja una región sobre la imagen.");return;}
      QSignalBlocker hold(crop);
      crop.setChecked(false);
      refresh();
    });
    connect(&clearCrop,&QPushButton::clicked,this,[this]{
      preview.region={};crop.setChecked(false);refresh();
    });
    connect(&annotate,&QPushButton::clicked,this,[this]{
      setCompact(false);
      live.setChecked(true);
      sources.at(3)->click();
      pen.setChecked(true);
    });
    connect(&micToggle,&QPushButton::clicked,&muteVoice,&QCheckBox::toggle);
    connect(&muteVoice,&QCheckBox::toggled,this,[this](bool on){
      micToggle.setText(on?"Activar voz":"Silenciar voz");
    });
    connect(&compact,&QPushButton::clicked,this,[this]{setCompact(!body.isHidden());});
    connect(&webToggle,&QPushButton::clicked,this,[this]{
      cameraOff=!cameraOff;
      if(cameraOff){camera.stop();webFrame={};}
      else if(cameraAvailable())camera.start();
      else {
        cameraOff=true;
        status.setText("La cámara ya no está disponible. Se mantiene la sesión sin cámara.");
      }
      refresh();
    });
    connect(&cam,&QComboBox::currentIndexChanged,this,[this]{refresh();});
    connect(&audio,&QComboBox::currentIndexChanged,this,[this]{refresh();});
    connect(&computer,&QCheckBox::toggled,this,[this]{refresh();});
    for(auto button:{&shape,&corner,&source,&scale,&fps,&format}) connect(button,&QComboBox::currentIndexChanged,this,[this]{refresh();});
    connect(&percent,&QSpinBox::valueChanged,this,[this]{refresh();});
    auto mixLayout=new QVBoxLayout(&mixPanel);
    mixLayout->setContentsMargins(10,6,10,6);
    mixPanel.setObjectName("mixPanel");
    layout->addWidget(&mixPanel);
    auto channel = [&](QCheckBox &silence, QSlider &slider, QProgressBar &meter,
                       QLabel &label, Track &track) {
      auto line = new QHBoxLayout;
      mixLayout->addLayout(line);
      silence.setMinimumWidth(150);
      line->addWidget(&silence);
      slider.setRange(0, 150);
      slider.setValue(100);
      slider.setAccessibleName(silence.text().replace("Silenciar", "Volumen"));
      line->addWidget(&slider, 2);
      label.setMinimumWidth(52);
      label.setText("100 %");
      line->addWidget(&label);
      meter.setFixedHeight(19);
      meter.setRange(0, 60);
      meter.setValue(0);
      meter.setFormat("—");
      meter.setAlignment(Qt::AlignCenter);
      meter.setAccessibleName(silence.text().replace("Silenciar", "Nivel"));
      line->addWidget(&meter, 3);
      connect(&slider, &QSlider::valueChanged, this, [&track, &label](int n) {
        track.gain = n;
        if (!n)
          track.clear();
        label.setText(QString::number(n) + " %");
      });
      connect(&silence, &QCheckBox::toggled, this, [this] { syncMute(); });
    };
    channel(muteVoice, voiceVolume, meterVoice, voiceLevel, mixer.voice);
    channel(muteSystem, systemVolume, meterSystem, systemLevel, mixer.system);
    pump.setTimerType(Qt::PreciseTimer);
    flushTimer.setSingleShot(true);
    connect(&flushTimer,&QTimer::timeout,this,&Panel::flushRecording);
    connect(&pump, &QTimer::timeout, this, &Panel::audioTick);
    status.setWordWrap(true);
    status.setTextFormat(Qt::PlainText);
    layout->addWidget(&status);
    grab.setVideoSink(&display);
    web.setCamera(&camera);
    web.setVideoSink(&face);
    timer.setTimerType(Qt::PreciseTimer);
    connect(&display, &QVideoSink::videoFrameChanged, this,
            [this](QVideoFrame frame) {
              if (stage != Idle && frame.isValid())
                latest = frame;
            });
    connect(&face, &QVideoSink::videoFrameChanged, this,
            [this](QVideoFrame frame) {
              if (stage != Idle && !cameraOff && cam.currentIndex() && frame.isValid())
                webFrame = frame;
            });
    connect(&start, &QPushButton::clicked, this, &Panel::beginPreview);
    connect(&record, &QPushButton::clicked, this, &Panel::prepare);
    connect(&stop, &QPushButton::clicked, this, &Panel::finish);
    connect(&play, &QPushButton::clicked, this,
            [this] { QDesktopServices::openUrl(QUrl::fromLocalFile(output)); });
    connect(&crop, &QCheckBox::toggled, this, [this] {
      preview.region = {};
      refresh();
    });
    connect(&mute, &QPushButton::toggled, this, [this](bool on) {
      syncMute();
      mute.setText(on ? "Activar audio" : "Silenciar todo");
      micToggle.setEnabled(!on);
    });
    connect(&pause, &QPushButton::clicked, this, [this] {
      if (stage == Recording) {
        elapsed += clock.elapsed();
        if (mixer.enabled() &&
            (!mixer.poll().isEmpty() || !mixer.render(elapsed, soundOnly ? nullptr : &encoder.audio,true)))
          return fail("Error al pausar el audio.");
        stage = Paused;
        if (!soundOnly)
          encoder.recorder.pause();
        status.setText("En pausa · Las fuentes siguen conectadas.");
      } else if (stage == Paused) {
        clock.restart();
        previous = -1;
        stage = Recording;
        mixer.poll();
        mixer.discard();
        if (!soundOnly)
          encoder.recorder.record();
      }
      refresh();
    });
    connect(&timer, &QTimer::timeout, this, &Panel::tick);
    auto lost = [this](bool on) {
      if (!on && stage != Idle && stage != Finishing)
        fail("Se interrumpió la fuente. Comprueba el archivo guardado.");
    };
    connect(&screen, &QScreenCapture::activeChanged, this, lost);
    connect(&window, &QWindowCapture::activeChanged, this, lost);
    connect(&camera,&QCamera::activeChanged,this,[this,lost](bool on){if(!cameraOff) lost(on);});
    connect(&screen, &QScreenCapture::errorOccurred, this,
            [this](auto, QString s) { fail(s); });
    connect(&window, &QWindowCapture::errorOccurred, this,
            [this](auto, QString s) { fail(s); });
    connect(&camera, &QCamera::errorOccurred, this,
            [this](auto, QString s) { fail(s); });
    connect(&encoder.recorder, &QMediaRecorder::errorOccurred, this,
            [this](auto, QString s) { fail(s); });
    connect(&encoder.recorder, &QMediaRecorder::recorderStateChanged, this,
            [this](auto state) {
              if (state == QMediaRecorder::StoppedState && stage != Idle)
                reset();
            });
    refresh();
  }
};
QDialog *create(){return new Panel;}
void quickRecord(QDialog *panel){static_cast<Panel*>(panel)->beginQuick();}
int checkInterface(){
  Panel panel;
  panel.show();
  for(auto size:{QSize(800,600),QSize(1170,735)}){
    panel.resize(size);
    for(auto b:panel.findChildren<QPushButton*>("source")){
      b->click();
      qApp->processEvents();
      qApp->processEvents();
      if(panel.width()>size.width() || panel.height()>size.height()){qWarning()<<size<<panel.size();return 1;}
      for(auto field:panel.findChildren<QPushButton*>())
        if(field->isVisible() && field->width()<field->sizeHint().width()){qWarning()<<field->text()<<field->width()<<field->sizeHint();return 2;}
    }
  }
  if(panel.QWidget::grab().isNull()) return 3;
  if(qEnvironmentVariableIsSet("DOCAPTURE_UI_PREVIEW"))panel.QWidget::grab().save("studio.png");
  auto pages=panel.findChild<QStackedWidget*>("properties");
  if(!pages || panel.sources.size()!=6)return 21;
  for(int i=0;i<panel.sources.size();++i){
    auto key=panel.sources[i]->findChild<QShortcut*>();
    if(!key || key->key()!=QKeySequence(QString("Alt+%1").arg(i+1)))return 22;
    key->activated();
    if(pages->currentIndex()!=i)return 23;
  }
  panel.sources.at(1)->click();
  QImage bg(960,540,QImage::Format_RGB32), camera(160,120,QImage::Format_RGB32);
  bg.fill(QColor("#eef3f8"));
  camera.fill(QColor("#116d88"));
  panel.cam.addItem("Cámara de prueba");
  panel.cam.setCurrentIndex(panel.cam.count()-1);
  // Simulate a vanished device without opening any real input.
  panel.beginPreview();
  if(panel.stage!=Panel::Idle || !panel.failed || !panel.start.isEnabled() ||
     !panel.status.text().contains("cámara"))return 10;
  panel.cam.setCurrentIndex(0);
  panel.audio.addItem("Entrada retirada");
  panel.audio.setCurrentIndex(panel.audio.count()-1);
  panel.beginPreview();
  if(panel.stage!=Panel::Idle || !panel.failed || !panel.start.isEnabled() ||
     !panel.status.text().contains("voz"))return 11;
  panel.audio.setCurrentIndex(0);
  panel.cam.setCurrentIndex(panel.cam.count()-1);
  panel.failed=false;
  panel.latest=QVideoFrame(bg);
  panel.webFrame=QVideoFrame(camera);
  panel.stage=Panel::Previewing;
  panel.refresh();
  qApp->processEvents();
  panel.tick();
  if(!panel.record.isEnabled() || !panel.preview.adjustCamera) return 4;
  auto &v=panel.preview;
  auto rect=[&]{
    auto s=v.pixmap().size();
    return cameraBox(s,v.shape,v.corner,v.percent,v.position)
      .translated((v.width()-s.width())/2,(v.height()-s.height())/2);
  };
  auto drag=[&](QPointF from,QPointF to){
    QMouseEvent down(QEvent::MouseButtonPress,from,v.mapToGlobal(from),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
    QMouseEvent up(QEvent::MouseButtonRelease,to,v.mapToGlobal(to),Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
    qApp->sendEvent(&v,&down);
    qApp->sendEvent(&v,&up);
  };
  auto middle=QRectF(v.rect()).center();
  drag(rect().center(),middle);
  if(QLineF(rect().center(),middle).length()>2 || panel.corner.currentIndex()!=4) return 5;
  drag(rect().bottomRight(),rect().bottomRight()+QPointF(15,15));
  if(panel.percent.value()<=23) return 6;
  panel.stage=Panel::Recording;
  panel.refresh();
  panel.setCompact(true);
  qApp->processEvents();
  if(!panel.stop.isVisible() || !panel.pause.isVisible() || !panel.body.isHidden()) return 7;
  panel.annotate.click();
  if(panel.body.isHidden() || !v.interactive || !v.pen) return 8;
  panel.stage=Panel::Idle;
  panel.refresh();
  if(!panel.start.isEnabled() || panel.stop.isVisible()) return 9;
  return 0;
}
} // namespace Studio
#ifdef Q_OS_WIN
#include <windows.h>
bool Studio::primaryPressed() {return (GetAsyncKeyState(VK_LBUTTON)&0x8000)!=0;}
#else
#include <X11/Xlib.h>
bool Studio::primaryPressed() {
  if(QGuiApplication::platformName()!="xcb") return false;
  static Display *display=XOpenDisplay(nullptr);
  if(!display) return false;
  Window root,child;
  int x,y,wx,wy;
  unsigned int state=0;
  return XQueryPointer(display,DefaultRootWindow(display),&root,&child,&x,&y,&wx,&wy,&state)
      && (state&Button1Mask);
}
#endif

