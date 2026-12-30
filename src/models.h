#pragma once
#include <QtCore>
class QWidget;

namespace Models {
struct Entry {
  QString code, name, kind;
  qint64 size;
  QByteArray sha;
  QUrl url() const;
  QString path(const QSettings &cfg) const;
  bool installed(const QSettings &cfg) const;
};
const QList<Entry> &catalog();
QString label(QString code);
QString active(const QSettings &cfg, const QString &code);
QStringList options(const QSettings &cfg, const QByteArray &list);
QString dataPath(const QSettings &cfg,const QString &executable);
QString stage(const QSettings &cfg, const QStringList &codes, const QString &base,
              const QString &dest, bool needOsd, bool needFont);
QString install(const Entry &,const QSettings &,QIODevice &);
QString download(const Entry &,const QSettings &,QWidget *parent);
}
