#pragma once
#include <QtWidgets>
namespace Updates {
struct Release {
  QString version, notes, url;
  QByteArray sha;
  qint64 size=0;
};
bool due(qint64 last,qint64 now);
QString assetName(QString version);
Release parse(QByteArray data,QString &error);
class Manager final:public QObject {
  QSystemTrayIcon *tray;
  QPointer<QDialog> dialog;
  QPointer<QLabel> status;
  QPointer<QPlainTextEdit> notes;
  QPointer<QPushButton> checkButton,installButton;
  Release release;
  bool working=false;
  QTimer periodic;
  QString message;
  void showState(QString s);
  void check(bool manual);
  void download();
  bool apply(QString dir);
public:
  std::function<bool()> blocked;
  explicit Manager(QSystemTrayIcon *icon);
  void open();
};
}
