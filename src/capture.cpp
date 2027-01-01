#include <QtMultimedia>
#include "capture.h"
#ifdef Q_OS_WIN
#include <windows.h>
#else
#include <QtDBus>
#include "kdecapture.h"
#include "rapid.h"
#include <X11/Xlib.h>
#include <X11/extensions/Xfixes.h>
#include <X11/keysym.h>
static const QString service = "org.freedesktop.portal.Desktop";
static const QString request = "org.freedesktop.portal.Request";
static bool failed = false;
static int collision(Display *, XErrorEvent *) {
  failed = true;
  return 0;
}
#endif
Capture::Capture(QObject *p) : QObject(p) {
  qApp->installNativeEventFilter(this);
}
Capture::~Capture() {
  hotkey(false);
  qApp->removeNativeEventFilter(this);
}
bool Capture::portal() {
#ifdef DOCAPTURE_TEST_PORTAL
  return true;
#endif
  return QGuiApplication::platformName().startsWith("wayland");
}
bool Capture::nativeEventFilter(const QByteArray &, void *event, qintptr *) {
#ifdef Q_OS_WIN
  auto msg = static_cast<MSG *>(event);
  if (registered && msg->message == WM_HOTKEY && msg->wParam == 1274) {
    emit triggered();
    return true;
  }
#else
  Q_UNUSED(event)
#endif
  return false;
}
bool Capture::hotkey(bool enabled, int index) {
  if (index < 0 || index >= 5)
    return false;
  if (registered == enabled)
    return true;
#ifdef Q_OS_WIN
  if (enabled) {
    const unsigned keys[] = {'7', VK_SNAPSHOT, VK_SNAPSHOT, VK_SNAPSHOT, 'C'};
    const unsigned mods[] = {MOD_CONTROL | MOD_SHIFT, 0, MOD_CONTROL, MOD_SHIFT,
                             MOD_CONTROL | MOD_ALT};
    registered =
        RegisterHotKey(nullptr, 1274, mods[index] | MOD_NOREPEAT, keys[index]);
  } else {
    UnregisterHotKey(nullptr, 1274);
    registered = false;
  }
#else
  if (!enabled) {
    delete findChild<QSocketNotifier *>();
    XCloseDisplay(static_cast<Display *>(display));
    display = nullptr;
    registered = false;
    return true;
  }
  if (QGuiApplication::platformName() != "xcb")
    return false;
  auto d = XOpenDisplay(nullptr);
  if (!d)
    return false;
  const KeySym keys[] = {XK_7, XK_Print, XK_Print, XK_Print, XK_c};
  const unsigned mods[] = {ControlMask | ShiftMask, 0, ControlMask, ShiftMask,
                           ControlMask | Mod1Mask};
  key = XKeysymToKeycode(d, keys[index]);
  if (!key) {
    XCloseDisplay(d);
    return false;
  }
  failed = false;
  auto prev = XSetErrorHandler(collision);
  for (unsigned mask : {0u, 2u, 16u, 18u})
    XGrabKey(d, key, mods[index] | mask, DefaultRootWindow(d), False,
             GrabModeAsync, GrabModeAsync);
  XSync(d, False);
  XSetErrorHandler(prev);
  if (failed) {
    XCloseDisplay(d);
    return false;
  }
  display = d;
  registered = true;
  auto notifier =
      new QSocketNotifier(ConnectionNumber(d), QSocketNotifier::Read, this);
  connect(notifier, &QSocketNotifier::activated, this, [this, d] {
    while (XPending(d)) {
      XEvent e;
      XNextEvent(d, &e);
      if (e.type == KeyPress)
        emit triggered();
    }
  });
#endif
  return enabled == registered;
}
bool Capture::kdeDirect() {
#ifdef Q_OS_LINUX
  auto bus=QDBusConnection::sessionBus();
  return portal() && bus.interface() &&
    bus.interface()->isServiceRegistered(KdeCapture::service).value();
#else
  return false;
#endif
}
void Capture::stopRapid(){
#ifdef Q_OS_LINUX
  if(rapid) rapid->stop("Sesión rápida finalizada.");
#endif
}
void Capture::portalShot(bool interactive) {
  portalImage=true; unknownSource=interactive;
#ifndef Q_OS_WIN
    const auto id=++requestId;
    auto bus = QDBusConnection::sessionBus();
    QString token = "doca" + QUuid::createUuid().toString(QUuid::Id128);
    requestPath = "/org/freedesktop/portal/desktop/request/" +
                  bus.baseService().mid(1).replace('.', '_') + "/" + token;
    if (!bus.connect(service, requestPath, request, "Response", this,
                     SLOT(response(uint, QVariantMap)))) {
      emit ready({}, "No se pudo conectar al portal.");
      return;
    }
    auto msg = QDBusMessage::createMethodCall(
        service, "/org/freedesktop/portal/desktop",
        "org.freedesktop.portal.Screenshot", "Screenshot");
    msg << QString()
        << QVariantMap{{"interactive", interactive}, {"handle_token", token}};
    auto *w = new QDBusPendingCallWatcher(bus.asyncCall(msg), this);
    auto path = requestPath;
    connect(w, &QDBusPendingCallWatcher::finished, this, [this, w, path] {
      QDBusPendingReply<QDBusObjectPath> r = *w;
      w->deleteLater();
      if (path != requestPath)
        return;
      if (r.isError())
        response(2, {{"error", r.error().message()}});
      else if (r.value().path() != path) {
        auto b = QDBusConnection::sessionBus();
        b.disconnect(service, path, request, "Response", this,
                     SLOT(response(uint, QVariantMap)));
        requestPath = r.value().path();
        if(!b.connect(service, requestPath, request, "Response", this,
                  SLOT(response(uint, QVariantMap))))
          response(2,{{"error","No se pudo recibir la respuesta del portal."}});
      }
    });
    QTimer::singleShot(120000, this, [this, id] {
      if (id==requestId && !requestPath.isEmpty())
        response(2, {{"error", "Tiempo de espera agotado."}});
    });
#endif
}
void Capture::grab(QScreen *screen, bool cursor, int waylandMode, bool selectingRegion) {
  cancelled=false;
  directImage=false;
  portalImage=unknownSource=false;
  capturedOutput.clear();
#ifdef Q_OS_LINUX
  if(portal()){
    directImage=true;
    if(waylandMode==Quick){
      if(!rapid) {
        rapid=new RapidSession(this,[this](QString reason){
          auto old=std::exchange(rapid,nullptr);
          if(old) old->deleteLater();
          emit rapidChanged(false,reason);
        });
        emit rapidChanged(true,"Sesión rápida · Compartiendo pantalla");
      }
      rapid->request([this](QImage img,QString error){emit ready(img,error);});
      return;
    }
    if(waylandMode==Interactive || waylandMode==Standard)
      return portalShot(waylandMode==Interactive);
    const bool specific=waylandMode==Monitor;
    if(specific && (!screen || screen->name().isEmpty())){
      emit ready({},"Monitor no disponible.");
      return;
    }
    if((!kwinUnavailable || specific) && kdeDirect()){
      auto job=new KdeCapture(this);
      job->start(specific?screen->name():QString(),waylandMode==Desktop,cursor,
          [this,specific,waylandMode,selectingRegion](QImage image,QString output,QString error){
        if(!image.isNull()){
          capturedOutput=output;
          emit ready(image,{});
          return;
        }
        if(error.endsWith("Cancelled")) {cancelled=true;emit ready({},"Captura cancelada.");return;}
        if(specific) {
          emit ready({},"No se pudo capturar ese monitor con KWin. Elige Sesión rápida o Selector del sistema.");
          return;
        }
        kwinUnavailable=true;
        portalShot(!selectingRegion && waylandMode!=Desktop && qApp->screens().size()>1);
      });
      return;
    }
    if(specific) {emit ready({},"KWin no está disponible.");return;}
    return portalShot(!selectingRegion && kwinUnavailable && waylandMode!=Desktop && qApp->screens().size()>1);
  }
#endif
  if (!screen) {
    emit ready({}, "Monitor no disponible");
    return;
  }
  QString warning;
  auto grabOne=[&](QScreen *screen){
  QImage img = screen->grabWindow(0).toImage().convertToFormat(
      QImage::Format_ARGB32_Premultiplied);
  img.setDevicePixelRatio(1);
  if (cursor && !img.isNull()) {
#ifdef Q_OS_WIN
    CURSORINFO ci{};
    ci.cbSize = sizeof(ci);
    ICONINFO ii{};
    if (GetCursorInfo(&ci) && (ci.flags & CURSOR_SHOWING) &&
        GetIconInfo(ci.hCursor, &ii)) {
      POINT origin = ci.ptScreenPos;
      MONITORINFO mi{};
      mi.cbSize = sizeof(mi);
      if (GetMonitorInfoW(MonitorFromPoint(origin, MONITOR_DEFAULTTONEAREST),
                          &mi) &&
          screen->geometry().contains(QCursor::pos())) {
        HDC dc = CreateCompatibleDC(nullptr);
        BITMAPINFO bi{};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = img.width();
        bi.bmiHeader.biHeight = -img.height();
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        void *bits = nullptr;
        auto bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (bmp && bits) {
          auto old = SelectObject(dc, bmp);
          memcpy(bits, img.constBits(), img.sizeInBytes());
          DrawIconEx(dc, origin.x - mi.rcMonitor.left - int(ii.xHotspot),
                     origin.y - mi.rcMonitor.top - int(ii.yHotspot), ci.hCursor,
                     0, 0, 0, nullptr, DI_NORMAL);
          GdiFlush();
          memcpy(img.bits(), bits, img.sizeInBytes());
          img.reinterpretAsFormat(QImage::Format_RGB32);
          SelectObject(dc, old);
        }
        if (bmp)
          DeleteObject(bmp);
        DeleteDC(dc);
      }
      if (ii.hbmMask)
        DeleteObject(ii.hbmMask);
      if (ii.hbmColor)
        DeleteObject(ii.hbmColor);
    }
#else
    auto d = XOpenDisplay(nullptr);
    int ev, er;
    if (d && XFixesQueryExtension(d, &ev, &er)) {
      auto cur = XFixesGetCursorImage(d);
      if (cur) {
        QImage ptr(cur->width, cur->height,
                   QImage::Format_ARGB32_Premultiplied);
        for (int i = 0; i < cur->width * cur->height; ++i)
          reinterpret_cast<QRgb *>(ptr.bits())[i] = cur->pixels[i];
        QPainter(&img).drawImage(
            QPoint(cur->x - cur->xhot, cur->y - cur->yhot) -
                screen->geometry().topLeft(),
            ptr);
        XFree(cur);
      }
    } else
      warning = "No hay soporte XFixes para el cursor.";
    if (d)
      XCloseDisplay(d);
#endif
  }
  return img;
  };
  QImage img;
  auto screens=qApp->screens();
  if(waylandMode==Desktop && screens.size()>1){
    QRect bounds;
    for(auto s:screens) bounds|=s->geometry();
    img=QImage(bounds.size(),QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::black);
    QPainter painter(&img);
    for(auto s:screens){
      auto tile=grabOne(s);
      if(tile.isNull()){ painter.end();emit ready({},"No se pudo capturar todo el escritorio.");return; }
      painter.drawImage(s->geometry().translated(-bounds.topLeft()),tile);
    }
  } else img=grabOne(screen);
  emit ready(img,
             img.isNull() ? "El sistema no devolvió una imagen." : warning);
}
void Capture::response(uint code, const QVariantMap &data) {
#ifndef Q_OS_WIN
  if (requestPath.isEmpty())
    return;
  QDBusConnection::sessionBus().disconnect(service, requestPath, request,
                                           "Response", this,
                                           SLOT(response(uint, QVariantMap)));
  requestPath.clear();
  if (code) {
    cancelled=code==1;
    emit ready({}, code == 1
                       ? "Captura cancelada"
                       : data.value("error", "Error del portal").toString());
    return;
  }
  auto uri=QUrl(data.value("uri").toString());
  QImage img;
  if(uri.isLocalFile() && QFileInfo(uri.toLocalFile()).isFile()) img.load(uri.toLocalFile());
  emit ready(img,
             img.isNull() ? "El portal no devolvió una imagen válida." : "");
#endif
}

void Capture::grabWindow(bool choose,bool cursor) {
  cancelled=false;portalImage=false;
  capturedOutput.clear();
  directImage=true;
  unknownSource=true;
#ifdef Q_OS_LINUX
  if(portal()){
    if(!kdeDirect()) return portalShot(true);
    auto job=new KdeCapture(this);
    job->start({},false,cursor,[this](QImage img,QString,QString err){
      if(err.endsWith("Cancelled")) {cancelled=true;emit ready({},"Selección cancelada.");return;}
      if(img.isNull()) return emit ready({},"KWin no pudo capturar la ventana. Prueba el selector del sistema.");
      emit ready(img,{});
    },choose?2:1);
    return;
  }
#endif
  if(!choose){
    WId id=0;
#ifdef Q_OS_WIN
    auto hwnd=GetForegroundWindow();
    if(hwnd && hwnd!=GetDesktopWindow() && hwnd!=GetShellWindow() && !IsIconic(hwnd))
      id=reinterpret_cast<WId>(hwnd);
#else
    if(auto d=XOpenDisplay(nullptr)){
      Atom type;
      int bits;
      unsigned long count,rest;
      unsigned char *data=nullptr;
      if(XGetWindowProperty(d,DefaultRootWindow(d),XInternAtom(d,"_NET_ACTIVE_WINDOW",False),
          0,1,False,XInternAtom(d,"WINDOW",False),&type,&bits,&count,&rest,&data)==Success
          && data && count==1 && bits==32) id=*reinterpret_cast<Window*>(data);
      if(data) XFree(data);
      XCloseDisplay(d);
    }
#endif
    QImage img;
    if(id && qApp->primaryScreen()) img=qApp->primaryScreen()->grabWindow(id).toImage();
    emit ready(img,img.isNull()?"No se encontró una ventana activa. Prueba Elegir ventana.":"");
    return;
  }
  auto windows=QWindowCapture::capturableWindows();
  if(windows.isEmpty()) return emit ready({},"No hay ventanas disponibles. Prueba la captura de región.");
  QDialog dialog;
  dialog.setWindowTitle("Elegir ventana");
  auto layout=new QVBoxLayout(&dialog);
  auto list=new QComboBox;
  list->setAccessibleName("Ventanas disponibles");
  list->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
  for(auto item:windows) list->addItem(item.description().isEmpty()?"Sin título":item.description());
  layout->addWidget(list);
  auto preview=new QLabel;
  preview->setAlignment(Qt::AlignCenter);
  preview->setMinimumSize(420,240);
  preview->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);
  layout->addWidget(preview,1);
  auto buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
  layout->addWidget(buttons);
  auto ok=buttons->button(QDialogButtonBox::Ok);
  ok->setText("Capturar");
  connect(buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
  connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
  QImage image;
  QMediaCaptureSession session;
  QWindowCapture stream;
  session.setWindowCapture(&stream);
  QVideoSink *sink=nullptr;
  auto select=[&](int i){
    stream.stop();
    session.setVideoSink(nullptr);
    delete sink;
    image={};
    ok->setEnabled(false);
    preview->setText("Cargando vista previa…");
    sink=new QVideoSink(&dialog);
    // Sample the latest frame instead of queueing full-resolution frames.
    auto sample=new QTimer(sink);
    connect(sample,&QTimer::timeout,sink,[&]{
      if(!stream.isActive()) return;
      auto frame=sink->videoFrame();
      if(!frame.isValid()) return;
      image=frame.toImage().copy();
      ok->setEnabled(!image.isNull());
      preview->setPixmap(QPixmap::fromImage(image).scaled(preview->size(),Qt::KeepAspectRatio,Qt::SmoothTransformation));
    });
    sample->start(100);
    session.setVideoSink(sink);
    stream.setWindow(windows.at(i));
    stream.start();
  };
  connect(&stream,&QWindowCapture::errorOccurred,&dialog,[&]{
    preview->setText("Vista previa no disponible. Elige otra ventana.");
    ok->setEnabled(false);
  });
  connect(list,&QComboBox::currentIndexChanged,&dialog,select);
  dialog.resize(640,440);
  select(0);
  bool accepted=dialog.exec()==QDialog::Accepted;
  stream.stop();
  session.setVideoSink(nullptr);
  delete sink;
  cancelled=!accepted;
  emit ready(accepted?image:QImage(),accepted?"":"Selección cancelada.");
}
