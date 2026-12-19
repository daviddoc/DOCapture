#pragma once
#include <QPdfDocument>
#include <QtWidgets>
namespace PdfView {
QList<int> pages(const QString &spec, int count);
QImage render(QPdfDocument &pdf, int page, int longestEdge, QRectF region = {});
QImage open(QWidget *owner, QSettings &cfg, const QString &path);
} // namespace PdfView
