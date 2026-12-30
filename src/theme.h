#pragma once
#include <QtWidgets>
namespace Theme {
inline void apply(int mode){
  auto &app=*qApp;
  auto palette=app.style()->standardPalette();
  const bool light=mode==1 || (mode==2 && app.styleHints()->colorScheme()==Qt::ColorScheme::Light);
  app.setProperty("lightTheme",light);
  palette.setColor(QPalette::Window,light?QColor("#f4f7fb"):QColor("#191f29"));
  palette.setColor(QPalette::Base,light?QColor("#ffffff"):QColor("#101722"));
  for(auto role:{QPalette::Text,QPalette::ButtonText,QPalette::WindowText})
    palette.setColor(role,light?QColor("#152b45"):QColor("#e8eef8"));
  palette.setColor(QPalette::PlaceholderText,light?QColor("#51647c"):QColor("#aabbd1"));
  palette.setColor(QPalette::Highlight,QColor("#2563eb"));
  palette.setColor(QPalette::HighlightedText,Qt::white);
  palette.setColor(QPalette::Accent,QColor("#60a5fa"));
  palette.setColor(QPalette::Link,QColor("#60a5fa"));
  app.setPalette(palette);
  QString css=QStringLiteral(R"CSS(
    QWidget {background:#191f29;color:#e8eef8;font-size:14px}
    QToolTip {color:#f5f9ff;background:#263852;border:1px solid #6084ac;padding:5px}
    QPushButton,QComboBox,QAbstractSpinBox {
      background:#2a3444;border:1px solid #404d60;border-radius:6px;
      padding:6px 8px;min-height:18px
    }
    QPushButton:hover,QComboBox:hover,QAbstractSpinBox:hover {background:#35445a;border-color:#637996}
    QPushButton::menu-indicator {image:url(:/ui/down.xpm);width:12px;height:8px;subcontrol-position:center right;right:6px}
    QPushButton:pressed {background:#1e3a5f}
    QPushButton:checked,QPushButton#primary {background:#60a5fa;color:#081c35;border-color:#74b2fd}
    QPushButton:checked:hover,QPushButton#primary:hover {background:#8ac2ff}
    QPushButton#primary:pressed {background:#4692eb}
    QPushButton:disabled,QPushButton#primary:disabled,QComboBox:disabled,QAbstractSpinBox:disabled {
      color:#97a6bb;background:#222b37;border-color:#344051
    }
    QPushButton#section,QPushButton#section:checked {
      text-align:left;padding:3px 5px;background:#202c3c;color:#b9d8ff;
      border:1px solid #2e4058;border-radius:5px;font-weight:bold
    }
    QPushButton#section:hover {background:#2b3e57}
    QCheckBox {spacing:7px;min-height:20px}
    QCheckBox::indicator {width:15px;height:15px;border:1px solid #8597b0;border-radius:4px;background:#111923}
    QCheckBox::indicator:hover {border-color:#9aceff}
    QCheckBox::indicator:checked {background:#60a5fa;border-color:#60a5fa;image:url(:/ui/check.xpm)}
    QCheckBox::indicator:disabled {background:#2c3542;border-color:#4b586b}
    QCheckBox::indicator:checked:disabled {background:#71829a}
    QCheckBox:disabled {color:#94a3b8}
    QListWidget,QPlainTextEdit,QLineEdit,QComboBox QAbstractItemView {
      background:#101722;border:1px solid #36465c;border-radius:4px;padding:4px;
      selection-background-color:#2563eb;selection-color:white
    }
    QAbstractSpinBox,QComboBox {padding-right:30px}
    QAbstractSpinBox QLineEdit,QComboBox QLineEdit {border:0;background:transparent;padding:0}
    QAbstractSpinBox::up-button,QAbstractSpinBox::down-button,QComboBox::drop-down {
      subcontrol-origin:border;width:26px;background:#374960;border-left:1px solid #4d627d
    }
    QAbstractSpinBox::up-button {subcontrol-position:top right;border-top-right-radius:6px;border-bottom:1px solid #202c3c}
    QAbstractSpinBox::down-button {subcontrol-position:bottom right;border-bottom-right-radius:6px}
    QComboBox::drop-down {subcontrol-position:top right;border-top-right-radius:6px;border-bottom-right-radius:6px}
    QAbstractSpinBox::up-button:hover,QAbstractSpinBox::down-button:hover,QComboBox::drop-down:hover {background:#2563eb}
    QAbstractSpinBox::up-button:pressed,QAbstractSpinBox::down-button:pressed {background:#1e3a5f}
    QAbstractSpinBox::up-arrow {image:url(:/ui/up.xpm);width:12px;height:8px}
    QAbstractSpinBox::down-arrow,QComboBox::down-arrow {image:url(:/ui/down.xpm);width:12px;height:8px}
    QListWidget::item {padding:5px}
    QListWidget::item:selected {background:#1e3a5f;color:#dbeafe;border-left:3px solid #60a5fa}
    QPushButton#section:focus,QPushButton:focus,QComboBox:focus,QAbstractSpinBox:focus,QLineEdit:focus,QPlainTextEdit:focus {border:1px solid #60a5fa}
    QSlider::sub-page:horizontal,QProgressBar::chunk {background:#60a5fa}
    QTextEdit {selection-background-color:#2563eb;selection-color:white}
    QScrollArea {border:0}
    QScrollBar:vertical {background:#131b27;width:13px;margin:0}
    QScrollBar::handle:vertical {background:#536986;min-height:28px;border-radius:4px;margin:2px}
    QScrollBar::handle:vertical:hover {background:#80baff}
    QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical {height:0}
    QScrollBar::add-page:vertical,QScrollBar::sub-page:vertical {background:transparent}
    QMenuBar {padding:2px 6px;background:#151b24;border-bottom:1px solid #29313e}
    QMenuBar::item {padding:5px 9px;background:transparent}
    QMenuBar::item:selected,QMenu::item:selected {background:#27476b}
    QMenu {padding:5px;border:1px solid #3c4656}
    QMenu::item {padding:7px 24px}
    QMenu::separator {height:1px;background:#374353;margin:5px}
    QPushButton#flat,QPushButton#tool {background:transparent;border:1px solid transparent;color:#d2dbe9}
    QPushButton#flat:hover,QPushButton#tool:hover {background:#2b384b}
    QPushButton#tool:checked {background:#65acff;color:#081c35}
    QPushButton#flat:focus,QPushButton#tool:focus {border:1px solid #579be6}
    QTabWidget::pane {border:0;border-top:1px solid #354050}
    QTabBar::tab {padding:9px 12px;color:#a8b7cc;border-bottom:2px solid transparent}
    QTabBar::tab:selected {color:#81baff;border-bottom:2px solid #60a5fa}
    QStatusBar {color:#a7b3c5;border-top:1px solid #303947}
    QStatusBar::item {border:0}
    QPushButton#space,QPushButton#source {background:transparent;color:#bfd0e4;border:1px solid transparent;padding:7px 10px}
    QPushButton#source {text-align:left;padding:9px}
    QPushButton#source:hover {background:#263548}
    QPushButton#space:hover {background:#203c5a}
    QPushButton#space:checked,QPushButton#source:checked {background:#203c5a;color:#a8d1ff;border-color:#365878}
    QPushButton#space:focus,QPushButton#source:focus {border:1px solid #60a5fa}
    QLabel#heading {font-weight:bold;font-size:17px;padding-bottom:5px}
    QLabel#hint {color:#a7b9d1}
    QLabel#clock {font-weight:bold;font-size:16px;padding:3px 6px}
    QWidget#mixPanel {border-top:1px solid #374253}
    QStackedWidget#properties {border-left:1px solid #374253}
    QProgressBar {background:#0d141e;border:1px solid #344256;border-radius:4px;text-align:center}
    QProgressBar::chunk {background:#3988e3;border-radius:3px}
    QPushButton#record:enabled {background:#be3348;color:white;border:1px solid #fd6a7c}
    QPushButton#stop:enabled {color:#ffabb6;border-color:#9c4a59;background:#462831}
    QSlider::groove:horizontal {background:#35445a;height:5px;border-radius:2px}
    QSlider::handle:horizontal {background:#b3d5ff;width:13px;border-radius:6px;margin:-4px 0}
    QLabel#subhead {font-size:15px;font-weight:bold;color:#91c4ff;padding:3px 0}
    QScrollBar:horizontal {background:#131b27;height:13px;margin:0}
    QScrollBar::handle:horizontal {background:#536986;min-width:28px;border-radius:4px;margin:2px}
    QScrollBar::handle:horizontal:hover {background:#80baff}
    QScrollBar::add-line:horizontal,QScrollBar::sub-line:horizontal {width:0}
    QScrollBar::add-page:horizontal,QScrollBar::sub-page:horizontal {background:transparent}
    QToolButton#family {background:transparent;color:#d2dbe9;border:1px solid transparent;border-radius:5px;padding:4px 19px 4px 5px}
    QToolButton#family:hover {background:#2b384b}
    QToolButton#family:checked {background:#65acff;color:#081c35}
    QToolButton#family:focus {border:1px solid #65acff}
    QToolButton#family::menu-button {width:17px;border:none;border-left:1px solid #536173}
    QToolButton#family::menu-arrow {image:url(:/ui/down.xpm);width:11px;height:7px}
    QSplitter::handle {background:#303c4f}
    QSplitter::handle:hover {background:#60a5fa}
    QComboBox QAbstractItemView {selection-background-color:#254971;selection-color:white}
    QMessageBox QLabel {padding:4px}
    QLineEdit:focus,QPlainTextEdit:focus,QAbstractSpinBox:focus,QComboBox:focus {border-color:#60a5fa}
  )CSS");
  css+=QStringLiteral(R"CSS(
    QDockWidget::title {background:#202b3b;color:#b9d6fb;padding:4px 5px}
    QMainWindow::separator {background:#303c4f;width:5px;height:5px}
    QMainWindow::separator:hover {background:#60a5fa}
    QCheckBox:focus,QRadioButton:focus,QListWidget:focus,QTabBar::tab:focus {outline:1px solid #65acff}
  )CSS");
  if(light){
    css.replace("ui/down.xpm","ui/downLight.xpm").replace("ui/up.xpm","ui/upLight.xpm");
    css+=QStringLiteral(R"CSS(
      QWidget {background:#f4f7fb;color:#142942}
      QToolTip {background:#102743;color:white}
      QPushButton,QComboBox,QAbstractSpinBox {background:white;color:#142942;border-color:#aabbd0}
      QPushButton:hover,QComboBox:hover,QAbstractSpinBox:hover {background:#e2edfc;border-color:#628cbb}
      QPushButton:disabled,QPushButton#primary:disabled,QComboBox:disabled,QAbstractSpinBox:disabled {background:#edf1f7;color:#67768b;border-color:#cdd7e3}
      QPushButton#primary,QPushButton#primary:hover {background:#1661ca;color:white;border-color:#1256b7}
      QPushButton#flat,QPushButton#tool,QToolButton#family,QPushButton#space,QPushButton#source {color:#183858;background:transparent}
      QPushButton#flat:hover,QPushButton#tool:hover,QToolButton#family:hover,QPushButton#space:hover,QPushButton#source:hover {background:#dbe9fb}
      QPushButton#tool:checked,QToolButton#family:checked,QPushButton#space:checked,QPushButton#source:checked,QPushButton#section {background:#d6e8ff;color:#103d74;border-color:#71a5e8}
      QToolButton#family::menu-button {border-left:1px solid #aebed1}
      QCheckBox::indicator {background:white;border-color:#637b96}
      QCheckBox::indicator:checked {background:#67adff;border-color:#236bc0}
      QCheckBox:disabled,QPushButton#flat:disabled {color:#68778a}
      QListWidget,QTextEdit,QPlainTextEdit,QLineEdit,QComboBox QAbstractItemView {background:white;color:#11243f;border-color:#acbfd5}
      QAbstractSpinBox::up-button,QAbstractSpinBox::down-button,QComboBox::drop-down {background:#dfeafa;border-color:#adbed4}
      QAbstractSpinBox::up-button:hover,QAbstractSpinBox::down-button:hover,QComboBox::drop-down:hover {background:#b4d4fa}
      QScrollBar:vertical,QScrollBar:horizontal {background:#e8eef6}
      QScrollBar::handle:vertical,QScrollBar::handle:horizontal {background:#869db8}
      QMenuBar,QMenu {background:white;border-color:#ccd8e7}
      QMenuBar::item:selected,QMenu::item:selected,QListWidget::item:selected {background:#d6e8ff;color:#103d74}
      QLabel#hint,QStatusBar,QTabBar::tab {color:#465d78;border-color:#bdcde0}
      QTabBar::tab:selected,QLabel#subhead {color:#114f9f;border-color:#1865ca}
      QDockWidget::title {background:#e1eaf6;color:#27476b}
      QMainWindow::separator,QSplitter::handle,QMenu::separator {background:#c9d6e6}
      QMainWindow::separator:hover,QSplitter::handle:hover {background:#3978d4}
      QProgressBar {background:#e4edf8;color:#11243f}
      QPushButton:focus,QPushButton#flat:focus,QPushButton#tool:focus,QToolButton#family:focus,QPushButton#space:focus,QComboBox:focus,QAbstractSpinBox:focus,QLineEdit:focus,QListWidget:focus,QPlainTextEdit:focus {border:1px solid #145ec7}
    )CSS");
  }
  css+=QStringLiteral(R"CSS(
    QWidget#home,QWidget#home QLabel {background:#101620}
    QLabel#welcome {font-size:25px;font-weight:600;color:#e5edfc}
    QPushButton#finder {background:#111924;border:1px solid #354258;border-radius:8px;padding:0}
    QPushButton#finder:hover,QPushButton#finder:focus {border-color:#65aaff}
    QPushButton#captureOptions {background:#60a5fa;border:1px solid #74b2fd;padding:2px 3px}
    QPushButton#captureOptions:hover {background:#8ac2ff}
    QPushButton#captureOptions:focus {border-color:white}
  )CSS");
  if(light)css+=QStringLiteral(R"CSS(
    QWidget#home,QWidget#home QLabel {background:#e8eef6}
    QLabel#welcome {color:#192f4d}
    QPushButton#finder {background:#ffffff;border-color:#b0bfd0}
    QPushButton#captureOptions {background:#1661ca;border-color:#1256b7}
    QPushButton#captureOptions:hover {background:#0b4eb4}
  )CSS");
  app.setStyleSheet(css);
}
}
