#pragma once
#include <QtWidgets>
class Capture : public QObject, public QAbstractNativeEventFilter {
  Q_OBJECT
  QString requestPath;
  void *display = nullptr;
  int key = 0;
  bool registered = false;
  bool nativeEventFilter(const QByteArray &, void *, qintptr *) override;

public:
  explicit Capture(QObject *p);
  ~Capture();
  bool hotkey(bool enabled, int index = 0);
  static bool portal();
  static bool kdeDirect();
  void grab(QScreen *screen, bool cursor, int waylandMode = 2);
  bool directImage = false;
public slots:
  void response(uint code, const QVariantMap &data);
signals:
  void ready(QImage image, QString message);
  void triggered();
};
