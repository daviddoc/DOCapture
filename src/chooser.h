#pragma once
#include <QFileDialog>
#ifdef Q_OS_LINUX
namespace Chooser {
QString getOpenFileName(QWidget*,const QString&,const QString& = {},const QString& = {});
QStringList getOpenFileNames(QWidget*,const QString&,const QString&,const QString&);
QString getSaveFileName(QWidget*,const QString&,const QString&,const QString&,QString* = nullptr);
QString getExistingDirectory(QWidget*,const QString&);
}
#else
using Chooser = QFileDialog;
#endif
