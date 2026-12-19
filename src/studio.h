#pragma once
#include <QtWidgets>
namespace Studio {
QRect cropRect(QSize size, QRectF region);
QRectF cameraBox(QSizeF target, int shape, int corner, int percent,
                 QPointF position = {-1,-1});
QImage compose(const QImage &screen, const QImage &camera, QRectF region,
               QSize output, int shape, int corner, int percent, bool mirror,
               QPointF position = {-1,-1});
QDialog *create();
void quickRecord(QDialog *panel);
int checkInterface();
int check(QString path);
} // namespace Studio
