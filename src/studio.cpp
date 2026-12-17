#include "studio.h"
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
QImage compose(const QImage &screen, const QImage &camera, QRectF region,
               QSize output, int shape, int corner, int percent, bool mirror) {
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
    double unit = qMin(target.width(), target.height()), margin = unit * .035,
           h = unit * percent / 100., w = h * (shape == 2 ? 16. / 9 : 1);
    QRectF box(
        offset.x() + ((corner % 2) ? target.width() - margin - w : margin),
        offset.y() + ((corner < 2) ? target.height() - margin - h : margin), w,
        h);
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
  QPointF anchor;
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
    QLabel::paintEvent(e);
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
  Tutorial fx;
  bool interactive=false, pen=false, writing=false;
  bool selectable = false;
  QRectF region;
  Preview() {
    setMouseTracking(true);
    setFocusPolicy(Qt::ClickFocus);
    setAlignment(Qt::AlignCenter);
    setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    setMinimumSize(320, 180);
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
  QTimer timer, pump;
  QElapsedTimer clock;
  qint64 elapsed = 0, previous = -1;
  int delay = 0, rate = 0;
  bool failed = false;
  QSize sizeOut, before, sourceSize;
  QString output, error;
  QWidget body, settings;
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
  QLabel status{"Configura las fuentes y pulsa Vista previa."};

  QComboBox source, audio, cam, shape, corner, scale, fps, format;
  QSpinBox countdown, percent;
  QCheckBox mirror{"Espejo"}, crop{"Recortar · arrastra en la vista previa"};
  QPushButton start{"Vista previa"}, record{"Grabar"}, pause{"Pausar"},
      stop{"Detener"}, mute{"Silenciar"}, play{"Abrir archivo"};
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
#ifdef Q_OS_WIN
    auto dir=QCoreApplication::applicationDirPath()+"/config";
#else
    auto dir=QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
#endif
    QSettings cfg(dir+"/studio.ini",QSettings::IniFormat);
    cfg.beginGroup(QString::number(preset.currentIndex()));
    if(!save && !cfg.contains("v")) {
      status.setText("Perfil vacío.");
      return;
    }
    if(save) cfg.setValue("v",1);
    auto item=[&](QString key,int value){
      if(save) cfg.setValue(key,value);
      return cfg.value(key,value).toInt();
    };
    int index=0;
    for(auto c:{&shape,&corner,&scale,&fps,&format,&colors})
      c->setCurrentIndex(qBound(0,item("menu"+QString::number(index++),c->currentIndex()),c->count()-1));
    for(auto c:{&mirror,&live,&halo,&clicks,&zoom,&split,&gate,&duck,&only})
      c->setChecked(item("flag"+QString::number(index++),c->isChecked())!=0);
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
    live.setEnabled(stage==Idle && video);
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
    settings.setEnabled(idle);
    only.setEnabled(idle);
    start.setEnabled(idle);
    record.setEnabled(
        checking && (soundOnly || (latest.isValid() && (!cam.currentIndex() ||
                                                        webFrame.isValid()))));
    stop.setEnabled(!idle && stage != Finishing);
    pause.setEnabled(running);
    pause.setText(stage == Paused ? "Reanudar" : "Pausar");
    mute.setEnabled(running && mixer.enabled());
    play.setEnabled(idle && !failed && encoder.frames > 0 &&
                    QFileInfo(output).size() > 0);
    crop.setEnabled(checking && !soundOnly);
    preview.selectable = checking && crop.isChecked();
    preview.setCursor(preview.selectable ? Qt::CrossCursor : Qt::ArrowCursor);
  }
  void reject() override {
    if (stage != Idle) {
      finish();
      return;
    }
    QDialog::reject();
  }
  void reset() {
    stage = Idle;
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
    preview.fx.strokes.clear();
    preview.fx.boardStrokes.clear();
    preview.fx.badge.invalidate();
    preview.fx.flash.invalidate();
    preview.fx.point({-1,-1},false);
    board.setChecked(false);
    preview.region = {};
    crop.setChecked(false);
    mute.setChecked(false);
    mute.setText("Silenciar");
    if (body.isHidden()) {
      body.show();
      resize(before);
    }
    if (failed)
      status.setText("Error · " + error);
    else if (encoder.frames && QFileInfo(output).size() > 0)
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
                        soundOnly ? nullptr : &encoder.audio)) {
        failed = true;
        error = "No se pudo completar el audio.";
      }
    }
    pump.stop();
    stage = Finishing;
    timer.stop();
    refresh();
    status.setText("Finalizando el archivo…");
    if (encoder.recorder.recorderState() == QMediaRecorder::StoppedState)
      reset();
    else
      encoder.recorder.stop();
  }
  void fail(QString reason) {
    if (stage == Idle)
      return;
    failed = true;
    error = reason;
    if (stage != Finishing)
      finish();
  }
  void beginPreview() {
    failed = false;
    output.clear();
    encoder.frames = 0;
    stage = Previewing;
    status.setText("Esperando permiso y fotogramas…");
    refresh();
    soundOnly = only.isChecked();
    QAudioDevice device;
    if (audio.currentIndex()) {
      device = devices.at(audio.currentIndex() - 1);
      if (!QMediaDevices::audioInputs().contains(device))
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
      status.setText("Escucha local desactivada para evitar acoples.");
      refresh();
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
      auto item = windows.at(idx - screens.size());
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
    auto result=compose(image, webFrame.toImage(), preview.region, size,
                   shape.currentIndex(), corner.currentIndex(), percent.value(),
                   mirror.isChecked());
    fx.paint(result);
    return result;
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
    before = size();
    lastView=-100;
    if(!live.isChecked() || soundOnly){
      body.hide();
      resize(750, 185);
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
          cam.currentIndex() && !webFrame.isValid() ? "Esperando cámara…"
          : crop.isChecked()
              ? "Marca la región. La cámara se añade al recorte al grabar."
              : "Vista previa · La cámara quedará integrada en el vídeo si "
                "está activa.");
      refresh();
      return;
    }
    if (!preview.region.isEmpty() && sourceSize != latest.size())
      return fail("Cambió la resolución. Vuelve a seleccionar la región.");
    if (stage == Countdown) {
      auto left = delay - clock.elapsed() / 1000;
      if (left > 0) {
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
      status.setText(QString("● GRABANDO   %1:%2   ·   %3 × %4")
                         .arg(previous / 60, 2, 10, QChar('0'))
                         .arg(previous % 60, 2, 10, QChar('0'))
                         .arg(sizeOut.width())
                         .arg(sizeOut.height()));
    }
    if (soundOnly) {
      status.setText(QString("● AUDIO   %1:%2   ·   WAV 48 kHz")
                         .arg(ms / 60000, 2, 10, QChar('0'))
                         .arg(ms / 1000 % 60, 2, 10, QChar('0')));
      return;
    }
    auto img = render(sizeOut, false);
    if (img.isNull())
      return fail("Se perdió la imagen.");
    if(live.isChecked() && ms-lastView>=66 && !isMinimized()){
      preview.setPixmap(QPixmap::fromImage(img.scaled(preview.size(),Qt::KeepAspectRatio,Qt::FastTransformation)));
      lastView=ms;
    }
    encoder.push(img, ms * 1000);
    if (!encoder.frames && ms > 5000)
      fail("El codificador no acepta fotogramas. Prueba otro formato.");
  }

public:
  Panel(QWidget *parent) : QDialog(parent) {
    setWindowTitle("DOCapture Studio · Grabación");
    setWindowFlag(Qt::WindowMinimizeButtonHint);
    resize(QSize(1040, 710).boundedTo(
        QWidget::screen()->availableGeometry().size()));
    auto layout = new QVBoxLayout(this);
    layout->addWidget(&body, 1);
    auto row = new QHBoxLayout(&body);
    row->setContentsMargins(0, 0, 0, 0);
    auto form = new QFormLayout(&settings);
    form->setContentsMargins(0, 0, 0, 0);
    row->addWidget(&settings);
    auto right = new QVBoxLayout;
    row->addLayout(right, 1);
    right->addWidget(&preview, 1);
    right->addWidget(&crop);
    auto tools = new QHBoxLayout;
    right->addLayout(tools);
    for(auto button:{&live,&halo,&clicks,&zoom,&board}) tools->addWidget(button);
    auto inkBar = new QHBoxLayout;
    right->addLayout(inkBar);
    colors.addItems({"Ámbar","Rojo","Turquesa","Blanco","Azul"});
    radius.setRange(12,80);
    radius.setValue(32);
    radius.setPrefix("Halo ");
    radius.setSuffix(" px");
    inkBar->addWidget(&pen);
    inkBar->addWidget(&colors);
    inkBar->addWidget(&radius);
    inkBar->addWidget(&undoInk);
    inkBar->addWidget(&clean);
    auto captions=new QHBoxLayout;
    right->addLayout(captions);
    caption.setPlaceholderText("Atajo o rótulo, p. ej. Ctrl + C");
    caption.setMaxLength(60);
    captions->addWidget(&caption);
    captions->addWidget(&showCaption);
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
    connect(&board,&QCheckBox::toggled,this,[this](bool on){preview.fx.board=on;});
    connect(&pen,&QCheckBox::toggled,this,[this](bool on){preview.pen=on;});
    connect(&colors,&QComboBox::currentIndexChanged,this,[this](int i){
      if(i>=0) preview.fx.color=QColor(QStringList{"#ffc233","#ff505c","#16d9b8","#ffffff","#389aff"}.at(i));
    });
    auto dynamicsRow=new QHBoxLayout;
    right->addLayout(dynamicsRow);
    dynamicsRow->addWidget(&gate);
    dynamicsRow->addWidget(&duck);
    auto presets=new QHBoxLayout;
    right->addLayout(presets);
    preset.addItems({"Perfil 1","Perfil 2","Perfil 3"});
    presets->addWidget(&preset);
    presets->addWidget(&savePreset);
    presets->addWidget(&loadPreset);
    connect(&savePreset,&QPushButton::clicked,this,[this]{profile(true);});
    connect(&loadPreset,&QPushButton::clicked,this,[this]{profile(false);});
    for(auto b:{&savePreset,&loadPreset,&undoInk,&clean,&showCaption}) b->setAutoDefault(false);
    for(auto b:{&live,&only}) connect(b,&QCheckBox::toggled,this,[this]{refresh();});

    auto note = new QLabel("Activa Anotar para señalar en la vista previa (necesario en Wayland y ventanas). "
                           "Mantén Studio fuera de la zona grabada. La pizarra tapa también la cámara.");
    note->setWordWrap(true);
    right->addWidget(note);
    preview.setText("Vista previa inactiva");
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
    for (auto c : {&source, &cam, &audio})
      c->setMaximumWidth(250);
    form->addRow("Fuente", &source);
    form->addRow("Voz", &audio);
    form->addRow(&computer);
    form->addRow("Cámara", &cam);
    form->addRow("Forma", &shape);
    form->addRow("Posición", &corner);
    form->addRow("Tamaño", &percent);
    form->addRow(&mirror);
    form->addRow("Lado máximo", &scale);
    form->addRow("FPS", &fps);
    form->addRow("Vídeo", &format);
    form->addRow("Cuenta atrás", &countdown);
    right->addWidget(&only);
    right->addWidget(&split);
    connect(&only, &QCheckBox::toggled, this, [this](bool on) {
      for (auto box : {&cam, &source, &shape, &corner, &scale, &fps, &format})
        box->setDisabled(on);
      mirror.setDisabled(on);
      percent.setDisabled(on);
    });
    auto channel = [&](QCheckBox &silence, QSlider &slider, QProgressBar &meter,
                       QLabel &label, Track &track) {
      auto line = new QHBoxLayout;
      layout->addLayout(line);
      silence.setMinimumWidth(150);
      line->addWidget(&silence);
      slider.setRange(0, 150);
      slider.setValue(100);
      slider.setAccessibleName(silence.text().replace("Silenciar", "Volumen"));
      line->addWidget(&slider, 2);
      label.setMinimumWidth(52);
      label.setText("100 %");
      line->addWidget(&label);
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
    connect(&pump, &QTimer::timeout, this, &Panel::audioTick);
    status.setWordWrap(true);
    status.setTextFormat(Qt::PlainText);
    layout->addWidget(&status);
    auto bar = new QHBoxLayout;
    layout->addLayout(bar);
    record.setObjectName("primary");
    mute.setCheckable(true);
    for (auto b : {&start, &record, &pause, &mute, &stop, &play}) {
      b->setAutoDefault(false);
      bar->addWidget(b);
    }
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
              if (stage != Idle && cam.currentIndex() && frame.isValid())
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
      mute.setText(on ? "Activar audio" : "Silenciar");
    });
    connect(&pause, &QPushButton::clicked, this, [this] {
      if (stage == Recording) {
        elapsed += clock.elapsed();
        if (mixer.enabled() &&
            !mixer.render(elapsed, soundOnly ? nullptr : &encoder.audio))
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
    connect(&camera, &QCamera::activeChanged, this, lost);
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
void open(QWidget *parent) {
  Panel dialog(parent);
  dialog.exec();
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
