#include "mixer.h"
#ifdef Q_OS_WIN
#include <windows.h>
#include <audioclient.h>
#include <mmdeviceapi.h>
#include <wrl/client.h>
#endif
namespace Studio {
QAudioFormat stereo() {
  QAudioFormat f;
  f.setSampleRate(48000);
  f.setChannelCount(2);
  f.setSampleFormat(QAudioFormat::Int16);
  return f;
}
static qint16 limit(int value) { return qint16(qBound(-32768, value, 32767)); }
void Track::clear() {
  pending.clear();
  partial.clear();
  overflow=false;
  phase = 0;
  peak = 0;
}
void Track::append(QByteArray data, QAudioFormat f) {
  if (!f.isValid() || data.isEmpty())
    return;
  if (!partial.isEmpty()) {
    partial += data;
    data = std::move(partial);
    partial.clear();
  }
  auto count = data.size() / f.bytesPerFrame();
  partial = data.mid(count * f.bytesPerFrame());
  if (muted || !gain) {
    pending.clear();
    peak = 0;
    return;
  }
  for (qsizetype i = 0; i < count; ++i) {
    auto ptr = data.constData() + i * f.bytesPerFrame();
    qint16 samples[2];
    for (int c = 0; c < 2; ++c) {
      float value = f.normalizedSampleValue(
          ptr + (c && f.channelCount() > 1 ? f.bytesPerSample() : 0));
      samples[c] =
          limit(qRound(qBound(-1.f, value, 1.f) * 32767 * gain / 100.));
      peak = qMax(peak, qAbs(int(samples[c])));
    }
    phase += 48000;
    while (phase >= f.sampleRate()) {
      // Keep at most four seconds of stereo S16. Never overwrite unread frames.
      if(pending.size()>=4*48000*4){overflow=true;return;}
      pending.append(reinterpret_cast<const char *>(samples), 4);
      phase -= f.sampleRate();
    }
  }

}
QByteArray Track::take(int frames) {
  int bytes = frames * 4;
  if (muted || !gain)
    pending.clear();
  auto data = pending.left(bytes);
  pending.remove(0, data.size());
  data.append(QByteArray(bytes - data.size(), 0));
  return data;
}
QByteArray mix(const QByteArray &voice, const QByteArray &desktop) {
  if (voice.size() != desktop.size() || voice.size() % 4)
    return {};
  QByteArray out(voice.size(), Qt::Uninitialized);
  for (qsizetype i = 0; i < voice.size(); i += 2) {
    qint16 a, b;
    memcpy(&a, voice.constData() + i, 2);
    memcpy(&b, desktop.constData() + i, 2);
    qint16 value = limit(int(a) + int(b));
    memcpy(out.data() + i, &value, 2);
  }
  return out;
}
bool Wave::header() {
  quint32 size = quint32(qMax<qint64>(0, file.size() - 44));
  if (!file.seek(0))
    return false;
  QDataStream out(&file);
  out.setByteOrder(QDataStream::LittleEndian);
  out.writeRawData("RIFF", 4);
  out << quint32(size + 36);
  out.writeRawData("WAVEfmt ", 8);
  out << quint32(16) << quint16(1) << quint16(2) << quint32(48000)
      << quint32(192000) << quint16(4) << quint16(16);
  out.writeRawData("data", 4);
  out << size;
  return out.status() == QDataStream::Ok;
}
bool Wave::begin(QString path) {
  file.setFileName(path);
  return file.open(QIODevice::WriteOnly | QIODevice::NewOnly) && header();
}
bool Wave::write(const QByteArray &pcm) {
  if (!file.isOpen())
    return true;
  if (file.pos() + pcm.size() > 4294967295LL)
    return false;
  return file.write(pcm) == pcm.size();
}
bool Wave::close() {
  if (!file.isOpen())
    return true;
  bool ok = header() && file.flush();
  bool empty = file.size() <= 44;
  file.close();
  if (empty)
    file.remove();
  return ok;
}
#ifdef Q_OS_WIN
class DesktopSource {
  Microsoft::WRL::ComPtr<IAudioClient> client;
  Microsoft::WRL::ComPtr<IAudioCaptureClient> capture;
  bool com = false;
  QAudioFormat format;

public:
  bool start() {
    auto hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    com = SUCCEEDED(hr);
    if (!com && hr != RPC_E_CHANGED_MODE)
      return false;
    Microsoft::WRL::ComPtr<IMMDeviceEnumerator> enumerator;
    Microsoft::WRL::ComPtr<IMMDevice> device;
    if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr,
                                CLSCTX_ALL,
                                IID_PPV_ARGS(enumerator.GetAddressOf()))) ||
        FAILED(enumerator->GetDefaultAudioEndpoint(eRender, eConsole,
                                                   device.GetAddressOf())) ||
        FAILED(
            device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr,
                             reinterpret_cast<void **>(client.GetAddressOf()))))
      return false;
    WAVEFORMATEX *wf = nullptr;
    if (FAILED(client->GetMixFormat(&wf)))
      return false;
    auto code =
        wf->wFormatTag == WAVE_FORMAT_EXTENSIBLE
            ? reinterpret_cast<WAVEFORMATEXTENSIBLE *>(wf)->SubFormat.Data1
            : wf->wFormatTag;
    format.setSampleRate(wf->nSamplesPerSec);
    format.setChannelCount(wf->nChannels);
    if (code == 3 && wf->wBitsPerSample == 32)
      format.setSampleFormat(QAudioFormat::Float);
    if (code == 1 && wf->wBitsPerSample == 16)
      format.setSampleFormat(QAudioFormat::Int16);
    if (code == 1 && wf->wBitsPerSample == 32)
      format.setSampleFormat(QAudioFormat::Int32);
    auto result = client->Initialize(AUDCLNT_SHAREMODE_SHARED,
                                     AUDCLNT_STREAMFLAGS_LOOPBACK, 1000000, 0,
                                     wf, nullptr);
    CoTaskMemFree(wf);
    return format.isValid() && SUCCEEDED(result) &&
           SUCCEEDED(
               client->GetService(IID_PPV_ARGS(capture.GetAddressOf()))) &&
           SUCCEEDED(client->Start());
  }
  bool read(Track &track) {
    UINT32 next = 0;
    while (true) {
      if (FAILED(capture->GetNextPacketSize(&next)))
        return false;
      if (!next)
        return true;
      BYTE *ptr = nullptr;
      UINT32 frames = 0;
      DWORD flags = 0;
      if (FAILED(capture->GetBuffer(&ptr, &frames, &flags, nullptr, nullptr)))
        return false;
      auto size = frames * format.bytesPerFrame();
      auto data = (flags & AUDCLNT_BUFFERFLAGS_SILENT)
                      ? QByteArray(size, 0)
                      : QByteArray(reinterpret_cast<char *>(ptr), size);
      if (FAILED(capture->ReleaseBuffer(frames)))
        return false;
      track.append(data, format);
    }
  }
  ~DesktopSource() {
    if (client)
      client->Stop();
    capture.Reset();
    client.Reset();
    if (com)
      CoUninitialize();
  }
};
#else
class DesktopSource {
  QProcess stream;

public:
  bool start() {
    QProcess command;
    command.start("pactl", {"get-default-sink"});
    if (!command.waitForFinished(1800) || command.exitCode())
      return false;
    auto sink = QString::fromUtf8(command.readAllStandardOutput()).trimmed();
    if (sink.isEmpty())
      return false;
    stream.start("parec",
                 {"--device=" + sink + ".monitor", "--raw", "--format=s16le",
                  "--channels=2", "--rate=48000", "--latency-msec=40"});
    return stream.waitForStarted(1500);
  }
  bool read(Track &track) {
    if (stream.state() == QProcess::NotRunning)
      return false;
    track.append(stream.readAllStandardOutput(), stereo());
    return true;
  }
  ~DesktopSource() {
    if (stream.state() != QProcess::NotRunning) {
      stream.terminate();
      if (!stream.waitForFinished(500))
        stream.kill();
    }
  }
};
#endif
Mixer::Mixer() = default;
Mixer::~Mixer() { stop(); }
bool Mixer::enabled() const { return mic || desktop; }
QString Mixer::start(QAudioDevice device, bool computer) {
  stop();
  if (computer) {
    desktop = std::make_unique<DesktopSource>();
    if (!desktop->start()) {
      stop();
      return "No se puede capturar la salida de audio predeterminada. "
             "Comprueba el dispositivo y, en Linux, pulseaudio-utils.";
    }
  }
  if (!device.isNull()) {
    auto format = device.isFormatSupported(stereo()) ? stereo()
                                                     : device.preferredFormat();
    mic = std::make_unique<QAudioSource>(device, format);
    mic->setBufferSize(format.bytesForDuration(250000));
    io = mic->start();
    if (!io) {
      stop();
      return "No se pudo abrir la entrada de voz.";
    }
  }
  return {};
}
QString Mixer::poll() {
  if (mic) {
    if (!io || mic->state() == QtAudio::StoppedState)
      return "Se interrumpió la entrada de voz.";
    voice.append(io->readAll(), mic->format());
  }
  if (desktop && !desktop->read(system))
    return "Se interrumpió el sonido del equipo. Comprueba la salida y los "
           "permisos.";
  if(!active){
    auto micPeak=voice.peak,pcPeak=system.peak;
    discard();
    voice.peak=micPeak;
    system.peak=pcPeak;
  }
  else if(voice.overflow || system.overflow)return "Audio acumulado durante más de cuatro segundos.";
  return {};
}
// Stereo 48 kHz, 20 ms blocks. Preserve the isolated recordings.
void Dynamics::process(QByteArray &voice, QByteArray &pc) {
  if ((!gate && !duck) || voice.size()!=pc.size() || voice.size()%4 || voice.isEmpty()) return;
  double power=0;
  for(qsizetype i=0;i<voice.size();i+=2) {
    qint16 v;
    memcpy(&v,voice.constData()+i,2);
    power+=double(v)*v;
  }
  double mean=power/(voice.size()/2);
  hold=mean>330*330 ? 9 : qMax(0,hold-1);
  voiceHold=mean>850*850 ? 15 : qMax(0,voiceHold-1);
  float micTarget=gate && !hold ? .08f : 1.f;
  float pcTarget=duck && voiceHold ? .25f : 1.f;
  auto apply=[](char *data,float gain){
    qint16 v;
    memcpy(&v,data,2);
    v=qint16(qRound(v*gain));
    memcpy(data,&v,2);
  };
  auto a=voice.data(), b=pc.data();
  for(qsizetype i=0;i<voice.size();i+=4) {
    micGain+=(micTarget-micGain)*(micTarget>micGain?.012f:.00045f);
    pcGain+=(pcTarget-pcGain)*(pcTarget<pcGain?.002f:.00015f);
    for(int j:{0,2}) {
      apply(a+i+j,micGain);
      apply(b+i+j,pcGain);
    }
  }
}
void Mixer::discard() {
  dynamics = Dynamics{dynamics.gate,dynamics.duck};
  voice.clear();
  system.clear();
}
bool Mixer::begin(QString path, bool split, bool audioOnly) {
  discard();
  frames = 0;
  auto base = path.left(path.lastIndexOf('.'));
  active = enabled();
  if (audioOnly && !master.begin(path))
    return false;
  if (split && mic && !left.begin(base + "-voz.wav"))
    return false;
  if (split && desktop && !right.begin(base + "-equipo.wav"))
    return false;
  return true;
}
bool Mixer::drain(QAudioBufferInput *output) {
  if (output)
    while (!queue.isEmpty() && output->sendAudioBuffer(queue.head()))
      queue.dequeue();
  return queue.isEmpty();
}
bool Mixer::render(qint64 elapsedMs, QAudioBufferInput *output, bool finalBlock) {
  if (!active)
    return true;
  auto target = elapsedMs * 48;
  if (target - frames > 48000 * 3)
    return false;
  while(target-frames >= (finalBlock?1:960)){
    const int count=int(qMin<qint64>(960,target-frames));
    auto a=voice.take(count), b=system.take(count);
    auto dryVoice=a, drySystem=b;
    dynamics.process(a,b);
    auto combined=mix(a,b);
    if (!left.write(dryVoice) || !right.write(drySystem) || !master.write(combined))
      return false;
    if (output)
      queue.enqueue(QAudioBuffer(combined, stereo(), frames * 1000000 / 48000));
    frames += count;
  }
  drain(output);
  return queue.size() <= 100;
}
bool Mixer::stop() {
  active = false;
  queue.clear();
  desktop.reset();
  io.clear();
  mic.reset();
  discard();
  bool ok = master.close();
  if (!left.close())
    ok = false;
  if (!right.close())
    ok = false;
  return ok;
}
} // namespace Studio
