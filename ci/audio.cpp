#include "mixer.h"
#include <cmath>

static QByteArray tone(int hz) {
  QByteArray result;
  for (int i = 0; i < 48000 * 7; ++i) {
    auto sample = qint16(5000 * std::sin(6.283185307 * hz * i / 48000.));
    result.append(reinterpret_cast<const char *>(&sample), 2);
    result.append(reinterpret_cast<const char *>(&sample), 2);
  }
  return result;
}
static void play(QProcess &p, QString sink, int hz) {
  p.start("paplay", {"--device=" + sink, "--raw", "--rate=48000",
                     "--channels=2", "--format=s16le", "--latency-msec=40"});
  p.write(tone(hz));
  p.closeWriteChannel();
}
static double energy(QString path, int hz) {
  QFile f(path);
  if (!f.open(QIODevice::ReadOnly))
    return -1;
  auto data = f.readAll().mid(44);
  if (data.size() < 48000 * 4 * 3)
    return -1;
  double result = 0;
  for (int b = 0; b + 4800 * 4 <= data.size(); b += 4800 * 4) {
    double re = 0, im = 0;
    for (int i = 0; i < 4800; ++i) {
      qint16 sample;
      memcpy(&sample, data.constData() + b + i * 4, 2);
      double angle = 6.283185307 * hz * i / 48000.;
      re += sample * std::cos(angle);
      im += sample * std::sin(angle);
    }
    result = qMax(result, std::hypot(re, im) / 2400.);
  }
  return result;
}
int main(int argc, char **argv) {
  QCoreApplication app(argc, argv);
  if (qEnvironmentVariable("PULSE_SERVER") !=
      "unix:/tmp/docapture-audio/native")
    return 1;
  QTemporaryDir tmp;
  if (!tmp.isValid())
    return 2;
  QAudioDevice device;
  for (auto d : QMediaDevices::audioInputs()) {
    qInfo() << d.id() << d.description();
    if (d.id() == "voice_input" || d.description().contains("VoiceTest"))
      device = d;
  }
  if (device.isNull())
    return 3;
  Studio::Mixer mixer;
  auto issue = mixer.start(device, true);
  if (!issue.isEmpty()) {
    qWarning() << issue;
    return 4;
  }
  QProcess first, second;
  play(first, "voice_sink", 440);
  play(second, "desktop_sink", 660);
  auto base = tmp.filePath("studio");
  if (!mixer.begin(base + ".wav", true, true))
    return 5;
  QTimer timer;
  QElapsedTimer clock;
  QObject::connect(&timer, &QTimer::timeout, [&] {
    auto issue = mixer.poll();
    if (!issue.isEmpty()) {
      qWarning() << issue;
      app.exit(6);
      return;
    }
    if (!mixer.render(qMax<qint64>(0, clock.elapsed() - 50), nullptr))
      app.exit(7);
    if (clock.elapsed() > 4800)
      app.quit();
  });
  timer.start(10);
  clock.start();
  int code = app.exec();
  if (!mixer.stop() || code)
    return 8;
  for (auto p : {&first, &second}) {
    p->terminate();
    p->waitForFinished(1000);
  }
  for (auto suffix : QStringList{"-voz.wav", "-equipo.wav", ".wav"}) {
    double a = energy(base + suffix, 440), b = energy(base + suffix, 660);
    qInfo() << suffix << "440 Hz" << a << "660 Hz" << b;
    if (a < 0 || b < 0 || (suffix == "-equipo.wav" ? a > 150 : a < 1000) ||
        (suffix == "-voz.wav" ? b > 150 : b < 1000))
      return 9;
  }
  return 0;
}
