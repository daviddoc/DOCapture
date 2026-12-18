#pragma once
#include <QtGui>
namespace Formats {
QImage read(QString path, QString &error);
bool write(QIODevice &device,const QImage &image,QString extension);
bool check();
}
