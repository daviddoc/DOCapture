#!/bin/bash
set -euo pipefail
build=${1:-build}
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
cmake --install "$build" --prefix "$out/usr"
install -Dm644 packaging/doca-capture.desktop "$out/usr/share/applications/doca-capture.desktop"
install -Dm644 packaging/doca-capture.svg "$out/usr/share/icons/hicolor/scalable/apps/doca-capture.svg"
tar -C "$out/usr" -czf "$build/DOCA-Capture-0.4.0-linux-x86_64.tar.gz" bin share
mkdir "$out/DEBIAN"
cat > "$out/DEBIAN/control" <<CONTROL
Package: doca-capture
Version: 0.4.0
Architecture: amd64
Maintainer: DOCA Capture <doca@localhost>
Depends: libqt6widgets6 (>= $(pkg-config --modversion Qt6Core)), libqt6network6, libqt6dbus6, qt6-qpa-plugins, libx11-6, libxfixes3
Recommends: qt6-wayland, xdg-desktop-portal
Suggests: tesseract-ocr, tesseract-ocr-spa, poppler-utils
Description: Captura de pantalla y edición de anotaciones con Qt 6
CONTROL
dpkg-deb --root-owner-group -Zxz --build "$out" "$build/DOCA-Capture-0.4.0-amd64.deb"
