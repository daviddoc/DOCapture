#!/bin/bash
set -euo pipefail
build=${1:-build}
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
if [[ -n ${DOCAPTURE_BINARY:-} ]]; then
  install -Dm755 "$DOCAPTURE_BINARY" "$out/usr/bin/DOCapture"
else
  cmake --install "$build" --prefix "$out/usr"
fi
version=$(sed -nE 's/^project\(DOCapture VERSION ([0-9.]+) .*/\1/p' CMakeLists.txt)
test -n "$version"
install -Dm644 packaging/docapture.desktop "$out/usr/share/applications/docapture.desktop"
install -Dm644 packaging/docapture.svg "$out/usr/share/icons/hicolor/scalable/apps/docapture.svg"
ln -s DOCapture "$out/usr/bin/DOCA-Capture"
tar -C "$out/usr" -czf "$build/DOCapture-${version}-linux-x86_64.tar.gz" bin share
mkdir "$out/DEBIAN"
cat > "$out/DEBIAN/control" <<CONTROL
Package: docapture
Replaces: doca-capture
Conflicts: doca-capture
Version: ${version}
Architecture: amd64
Maintainer: DOCapture <doca@localhost>
Depends: libqt6multimedia6 (>= 6.8), libqt6pdf6, libqt6widgets6 (>= $(pkg-config --modversion Qt6Core)), libqt6network6, libqt6dbus6, qt6-qpa-plugins, qt6-image-formats-plugins, libheif1, libx11-6, libxfixes3
Recommends: libheif-plugin-libde265, qt6-wayland, xdg-desktop-portal, pipewire, pulseaudio-utils
Suggests: tesseract-ocr, tesseract-ocr-spa, poppler-utils
Description: Captura, grabación de tutoriales y anotaciones con Qt 6
CONTROL
dpkg-deb --root-owner-group -Zxz --build "$out" "$build/DOCapture-${version}-amd64.deb"
