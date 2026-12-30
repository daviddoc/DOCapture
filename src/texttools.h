#pragma once
#include <QtWidgets>

namespace TextTools {
enum Rule { Hyphen, Paragraph, Spacing, Margin };
struct Change {
  int start, length;
  QString replacement;
  Rule rule;
  bool enabled;
};
QString normalize(QString raw);
QList<Change> suggest(const QString &source);
QString apply(const QString &source, const QList<Change> &changes);
QImage prepare(QImage image, int filter, int turn, bool enlarge);
QStringList languages(const QString &output);
QString format(QString text, bool markdown);
void review(QWidget *owner, QString raw, QString title);
bool run(QWidget *, QSettings &, const QString &, QStringList,
         const QByteArray &, QByteArray &, QString, QString directory = {});
bool quickCopy(QWidget *, QSettings &, QImage);
void searchable(QWidget *, QSettings &, QString source, int count,
                std::function<QImage(int)> render);
void manageModels(QWidget *, QSettings &, const QByteArray &);
void models(QWidget *, QSettings &);
void engines(QWidget *owner, QSettings &cfg);
void recognize(QWidget *owner, QSettings &cfg, QImage input, bool lens = false);
void pdf(QWidget *owner, QSettings &cfg);
void clipboard(QWidget *owner, QSettings &cfg);
} // namespace TextTools
