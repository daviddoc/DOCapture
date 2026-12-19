#pragma once
#include <QtMultimedia>
#include <memory>
namespace Studio {
QAudioFormat stereo();
class Track {
  QByteArray pending, partial;
  qint64 phase = 0;

public:
  int gain = 100, peak = 0;
  bool muted = false, overflow = false;
  void append(QByteArray data, QAudioFormat format);
  QByteArray take(int frames);
  void clear();
};
QByteArray mix(const QByteArray &voice, const QByteArray &desktop);
class Wave {
  QFile file;
  bool header();

public:
  bool begin(QString path);
  bool write(const QByteArray &pcm);
  bool close();
  ~Wave() { close(); }
};
class DesktopSource;
struct Dynamics {
  bool gate=false, duck=false;
  float micGain=1, pcGain=1;
  int hold=0, voiceHold=0;
  void process(QByteArray &voice, QByteArray &pc);
};
class Mixer {
  std::unique_ptr<DesktopSource> desktop;
  std::unique_ptr<QAudioSource> mic;
  QPointer<QIODevice> io;
  Wave left, right, master;
  bool active = false;
  QQueue<QAudioBuffer> queue;
  qint64 frames = 0;

public:
  Mixer();
  ~Mixer();
  Dynamics dynamics;
  Track voice, system;
  QString start(QAudioDevice device, bool computer);
  QString poll();
  bool begin(QString path, bool split, bool audioOnly);
  void discard();
  bool stop();
  bool enabled() const;
  bool drain(QAudioBufferInput *output);
  bool render(qint64 elapsedMs, QAudioBufferInput *output, bool finalBlock=false);
};
} // namespace Studio
