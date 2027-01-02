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
enum class State { Idle, Checking, Current, Available, Downloading, Failed };
void renderIndicator(QPushButton *button,State state,QString version={},int percent=0);
class Manager final:public QObject {
  QSystemTrayIcon *tray;
  QPointer<QDialog> dialog;
  QPointer<QLabel> status;
  QPointer<QPlainTextEdit> notes;
  QPointer<QPushButton> checkButton,installButton;
  QPointer<QPushButton> indicator;
  State state=State::Idle;
  int progress=0;
  void refreshIndicator();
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
  void attach(QPushButton *button);
  void open();
};
}
