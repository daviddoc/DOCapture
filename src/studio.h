#pragma once
#include <QtWidgets>
namespace Studio {
QRect cropRect(QSize size, QRectF region);
QImage compose(const QImage &screen, const QImage &camera, QRectF region,
               QSize output, int shape, int corner, int percent, bool mirror);
void open(QWidget *parent);
int check(QString path);
} // namespace Studio
