set -eu
base=$(mktemp -d)
trap 'rm -rf "$base"' EXIT
exe="$base/DOCapture portable"
mkdir "$base/config" "$base/captures" "$base/projects"
echo keep > "$base/config/local"
echo keep > "$base/captures/original"
echo keep > "$base/projects/editable"
printf '#!/bin/sh\nexit 0\n' > "$exe"
chmod +x "$exe"
mkdir "$base/update"
printf '#!/bin/sh\n# new version\nexit 0\n' > "$base/update/package"
hash=$(sha256sum "$base/update/package" | cut -d' ' -f1)
sh src/update-linux.sh "$base/update" "$exe" 99999999 "$hash"
grep -q 'new version' "$exe"
test -f "$base/update/previous"
mkdir "$base/corrupt"
echo invalid > "$base/corrupt/package"
sh src/update-linux.sh "$base/corrupt" "$exe" 99999999 "$hash"
grep -q failed "$base/corrupt/result"
grep -q 'new version' "$exe"
mkdir "$base/rollback"
printf '#!/bin/sh\n[ "$(basename "$0")" = package ]\n' > "$base/rollback/package"
hash=$(sha256sum "$base/rollback/package" | cut -d' ' -f1)
sh src/update-linux.sh "$base/rollback" "$exe" 99999999 "$hash"
grep -q rollback "$base/rollback/result"
grep -q 'new version' "$exe"
for f in config/local captures/original projects/editable;do grep -qx keep "$base/$f";done
echo 'Install, hash mismatch, rollback and portable files OK'
