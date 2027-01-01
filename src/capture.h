#pragma once
#include <QtWidgets>
class RapidSession;
class Capture : public QObject, public QAbstractNativeEventFilter {
  Q_OBJECT
  QString requestPath;
  quint64 requestId=0;
  RapidSession *rapid=nullptr;
  bool kwinUnavailable=false;
  void portalShot(bool interactive);
  void *display = nullptr;
  int key = 0;
  bool registered = false;
  bool nativeEventFilter(const QByteArray &, void *, qintptr *) override;

public:
  explicit Capture(QObject *p);
  ~Capture();
  bool hotkey(bool enabled, int index = 0);
  static bool portal();
  enum Mode { Automatic, Desktop, Interactive, Standard, Quick, Monitor };
  static bool kdeDirect();
  QString capturedOutput;
  void stopRapid();
  bool cancelled=false;
  bool portalImage=false, unknownSource=false;
  void grabWindow(bool choose,bool cursor);
  void grab(QScreen *screen, bool cursor, int waylandMode = Automatic, bool selectingRegion=false);
  bool directImage = false;
public slots:
  void response(uint code, const QVariantMap &data);
signals:
  void ready(QImage image, QString message);
  void triggered();
  void rapidChanged(bool active,QString message);
};
