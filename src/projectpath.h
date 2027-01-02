#pragma once
#include <QString>
namespace ProjectPath {
inline bool accepts(const QString &path){return path.endsWith(".svg",Qt::CaseInsensitive);}
inline QString output(QString path){
  if(!path.isEmpty() && !accepts(path))path+=".svg";
  return path;
}
}
