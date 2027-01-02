set -euo pipefail
version=$1
expected=$(realpath "$2")
root=$(mktemp -d)
export QT_QPA_PLATFORM=offscreen XDG_CONFIG_HOME="$root/xdg"
mkdir -p "$root/config/shared" "$root/captures" "$root/projects"
for d in config/shared captures projects;do echo keep > "$root/$d/check";done
curl -fsSL --retry 3 https://github.com/daviddoc/DOCapture/releases/download/v0.36.2/DOCapture-0.36.2-fuentes.zip -o "$root/base.zip"
echo "eb60c83a3f9dbe3e408fa15f1d69cc7bcf917684587493c7dd3158d285da0505  $root/base.zip" | sha256sum -c -
unzip -q "$root/base.zip" -d "$root/base"
src="$root/base/src"
/usr/lib/qt6/libexec/rcc "$src/ui.qrc" -o "$root/resources.cpp"
exe="$root/Test portable"
g++ -std=c++20 -fPIC -I"$src" '-DDOCAPTURE_VERSION="0.36.2"' tests/live-update.cpp "$src/updates.cpp" "$root/resources.cpp" $(pkg-config --cflags --libs Qt6Widgets Qt6Network) -o "$exe"
cp "$exe" "$root/control"
"$exe" "$version"
for i in {1..300};do
  if test -s "$root/.docapture.lock";then break;fi
  sleep .2
done
test -s "$root/.docapture.lock"
pid=$(head -1 "$root/.docapture.lock")
test "$(readlink "/proc/$pid/exe")" = "$exe"
cmp "$exe" "$expected"
cmp "$root/control" "$root"/.docapture-update-*/previous
grep -qx installed "$root"/.docapture-update-*/result
for d in config/shared captures projects;do grep -qx keep "$root/$d/check";done
kill "$pid"
echo "0.36.2 updater -> $version OK: public API, consent, download, backup, restart and data"
