#pragma once
#include <QString>
namespace ProjectPath {
inline bool accepts(const QString &path) {
  return path.endsWith(".docap", Qt::CaseInsensitive) ||
         path.endsWith(".docacap", Qt::CaseInsensitive);
}
inline QString output(QString path) {
  if (path.isEmpty())
    return {};
  if (path.endsWith(".docacap", Qt::CaseInsensitive))
    path.chop(8);
  if (!path.endsWith(".docap", Qt::CaseInsensitive))
    path += ".docap";
  return path;
}
} // namespace ProjectPath
