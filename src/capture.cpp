#include "capture.h"
#ifdef Q_OS_WIN
#include <windows.h>
#else
#include <QtDBus>
#include "kdecapture.h"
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
  return QGuiApplication::platformName().startsWith("wayland");
}
bool Capture::nativeEventFilter(const QByteArray &, void *event, qintptr *) {
#ifdef Q_OS_WIN
  auto msg = static_cast<MSG *>(event);
  if (msg->message == WM_HOTKEY && msg->wParam == 1274) {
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
#ifdef Q_OS_WIN
  return false;
#else
  return portal() && !KdeCapture::program().isEmpty();
#endif
}
void Capture::grab(QScreen *screen, bool cursor, int waylandMode) {
  directImage=false;
#ifndef Q_OS_WIN
  if (waylandMode!=2 && kdeDirect()) {
    KdeCapture::start(this,KdeCapture::program(),waylandMode==1,cursor,[this](QImage image) {
      if(image.isNull()){
        emit ready({}, "Spectacle no devolvió la captura. Elige «Selector del sistema» en Captura.");
        return;
      }
      directImage=true;
      emit ready(image,{});
    });
    return;
  }
#endif
#ifndef Q_OS_WIN
  if (portal()) {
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
        << QVariantMap{{"interactive", true}, {"handle_token", token}};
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
        b.connect(service, requestPath, request, "Response", this,
                  SLOT(response(uint, QVariantMap)));
      }
    });
    QTimer::singleShot(120000, this, [this, token] {
      if (requestPath.endsWith(token))
        response(2, {{"error", "Tiempo de espera agotado."}});
    });
    return;
  }
#endif
  if (!screen) {
    emit ready({}, "Monitor no disponible");
    return;
  }
  QImage img = screen->grabWindow(0).toImage().convertToFormat(
      QImage::Format_ARGB32_Premultiplied);
  img.setDevicePixelRatio(1);
  QString warning;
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
    emit ready({}, code == 1
                       ? "Captura cancelada"
                       : data.value("error", "Error del portal").toString());
    return;
  }
  QImage img(QUrl(data.value("uri").toString()).toLocalFile());
  emit ready(img,
             img.isNull() ? "El portal no devolvió una imagen válida." : "");
#endif
}
