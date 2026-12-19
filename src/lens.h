#pragma once
#include <QtWidgets>
namespace OcrLens {
struct Word {
  QRect rect;
  QString text, paragraph, line;
  double confidence;
};
QList<Word> parse(const QByteArray &data, QSize size);
QString selection(const QList<Word> &words, int first, int last);
void show(QWidget *owner, const QImage &image, const QByteArray &data,
          QSettings &cfg);
} // namespace OcrLens
