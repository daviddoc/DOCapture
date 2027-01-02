#pragma once
#include "portable.h"
#include "actionbar.h"
#include "canvasview.h"
#include "capture.h"
#include "panels.h"
#include "recovery.h"
#include "scrollshot.h"
#include <functional>
#include <memory>
#include <optional>

QString folder();
void prepareEditor();

class Editor : public QMainWindow {
  friend class Resident;
  static QIcon toolIcon(int tool);
  QAction *closeImage=nullptr;
  QMenu *mainMenu=new QMenu(this);
  QWidget *home=new QWidget;
  QList<QPushButton*> documentButtons;
  Canvas *canvas = new Canvas;
  QLabel *homeHint=new QLabel;
  QTimer homeTimer;
  void fitHeader();
  void resizeEvent(QResizeEvent *event) override;
  void dragEnterEvent(QDragEnterEvent *e) override;
  void dropEvent(QDropEvent *e) override;
  CanvasView *viewPort=nullptr;
  std::function<void()> suspend;
  bool rapidActive=false;
  bool simulatedTray=false;
  Capture cap{this};
  QSettings cfg{folder() + "/capture.ini", QSettings::IniFormat};
  QComboBox *screens = new QComboBox;
  QComboBox *waylandMode = nullptr;
  QSpinBox *delay = new QSpinBox, *stroke = new QSpinBox;
  QCheckBox *cursor = new QCheckBox("Incluir cursor"),
            *region = new QCheckBox("Seleccionar región"),
            *shortcut = new QCheckBox("Atajo global");
  QListWidget *layers = new QListWidget;
  QList<QPushButton *> tools;
  QPushButton *undoBtn, *redoBtn, *color;
  QSystemTrayIcon *tray = nullptr;
  QPointer<QDialog> studio;
  quint64 savedRevision=0;
  bool dirty = false, busy = false;
  bool fromTray=false;
  void cancelSelection();
  QStringList names = {"Mover",      "Recortar", "Flecha",    "Rectángulo",
                       "Elipse",     "Paso",     "Texto",     "Lápiz",
                       "Cubrir",     "Resaltar", "Bocadillo", "Pixelar",
                       "Desenfocar", "Foco",     "Lupa", "Tutorial", "Trazos", "Imagen"};
  QComboBox *styles = new QComboBox;
  QPushButton *keysButton=new QPushButton;
  QComboBox *firstEnd=new QComboBox,*lastEnd=new QComboBox;
  QLabel *propertyHint = new QLabel;
  QScrollArea *toolArea = new QScrollArea;
  QTabWidget *tabs=new QTabWidget;
  QLabel *title=new QLabel;
  QPushButton *fillButton=nullptr, *stepOptions=nullptr;
  QCheckBox *outline=new QCheckBox("Trazo"),*filled=new QCheckBox("Relleno");
  QSpinBox *rotation=new QSpinBox, *fontSize=new QSpinBox;
  static QIcon sample(QColor c);
  QComboBox *aspect=new QComboBox;
  QColor currentFill() const;
  QPushButton *favorite=new QPushButton("Estilos");
  QPushButton *organizeSet=new QPushButton("Alinear y distribuir");
  QList<QShortcut*> toolKeys;
  const QString defaultKeys="VCFRENTPOHBDXALJU";
  QString keyFor(int i) const;
  QPushButton *shadeButton=new QPushButton("Sombra…");
  QPushButton *textButton=new QPushButton("Editar texto…");
  int activeType() const;
  Mark currentStyle() const;
  void stylesMenu(QMenu *menu);
  void shadowDialog();
  bool readyForOutput();
  void copyImage();
  void contextAt(QPoint global);
  void oldFavorite();
  void refreshStyle();
  QPushButton *removeButton=nullptr;
  std::shared_ptr<Recovery> recoveryOwner;
  Recovery &recovery;
  QTimer recoveryTimer;
  QString restoredFrom,svgPath;
  QDateTime svgModified;
  EditorPanels *panels=nullptr;
  void discardSnapshots();
  void setRecovery(int seconds);
  void recoveryOptions();
  void changeTheme(int mode);
  void setupAppearance(QMenu *view,ActionBar *top);
public:
  bool recover(bool startup=false);
private:
  bool testingUI=false;
  struct Family {
    QString name;
    QList<int> ids;
    QToolButton *button=nullptr;
    int current=-1;
  };
  QList<Family> families={{"Formas",{Box,Oval}},{"Textos",{Text,Bubble}},
    {"Dibujo",{Pen,Highlight}},{"Tutoriales",{TutorialMark,StrokeMark}},{"Privacidad",{Cover,Mosaic,Blur}},{"Atención",{Focus,Lens}}};
  QList<QFrame*> rules;
  void choose(Family &f,int i);
  void installFamilies(QVBoxLayout *bar);
  void paletteDialog();
  void applyAppearance();
  void settingsDialog();
  void numbers();
  void colorDialog();
  QCheckBox *shown=new QCheckBox("Visible"), *locked=new QCheckBox("Bloquear");
  QSpinBox *opacity=new QSpinBox;
  QLineEdit *titleEdit=new QLineEdit;
  void applyLayer();
  void arrangeDialog();
  void frameDialog();
  void combine();
  using Fn = std::function<void()>;
  QPushButton *button(QBoxLayout *row, QString title, Fn fn,
                      QString keys = {});
  void info(QString s);
  bool confirm();
  bool exportImage(const QImage &im);
  bool save(bool project,bool flattened=false,bool saveAs=false);
  void openPdf(QString path = {});
  void open(QString path = {});
  std::optional<quint64> layerRevision;
  void syncLayers(const Page &doc);
  void sync();
  void monitors();

public:
  enum Request { Normal, Repeat, ActiveWindow, ChooseWindow, Popup, Element, Scrolling };
  Request request=Normal;
  static QIcon brandIcon(QString name);
  Editor(bool testing = false, Capture *keysOwner=nullptr,std::shared_ptr<Recovery> shared={});
  void hotkeyAction();
  bool checkInterface();
  std::optional<ScrollShot::Series> series;
  QTimer nextFrame;
  int idleFrames=0,samples=0;
  bool sampling=false,stopSeries=false;
  void sampleFrame();
  void reviewSeries(QString reason,bool resume);
  void appendFrame(const QImage &frame);
  QCheckBox *refresh = nullptr;
  int pending = 0;
  QPointer<QScreen> target,lastTarget;
  int lastMode=Capture::Automatic;
  QString lastOutput;
  bool lastCursor=false;
  QRect lastRect;
  QSize lastSize;
  QByteArray lastSource;
  int activeMode=Capture::Automatic;
  QByteArray captureSource() const;
  void deliver(int action, QImage img, QString msg);
  void archiveCapture(const QImage &img);
  void loadCapture(const QImage &img,const QString &msg);
  bool afterCrop = false, quickRegion = false;
  void showStudio(bool quick=false);
  void reveal();
  int mode() const;
  void take(bool crop, bool quick = false, bool desktop=false, Request kind=Normal);
  bool studioToTray=false;
  bool exiting=false;
  bool eventFilter(QObject *obj,QEvent *event) override;
  virtual bool trayAvailable() const;
  void background();
  void exitApplication();
  void closeEvent(QCloseEvent *e) override;
};
