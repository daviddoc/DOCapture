set -eu
PATH=/usr/bin:/bin
export PATH
dir=$1
exe=$2
pid=$3
sha=$4
stage="$dir/package"
backup="$dir/previous"
cd "$dir"
i=0
while kill -0 "$pid" 2>/dev/null; do
  i=$((i+1))
  [ "$i" -lt 300 ] || exit 1
  sleep .1
done
# The previous binary stays runnable until the final same-volume rename.
if printf '%s  package\n' "$sha" | sha256sum -c - &&
   chmod 755 "$stage" &&
   timeout 40 "$stage" -platform offscreen --self-test &&
   cp -p "$exe" "$backup" &&
   mv -f "$stage" "$exe"; then
  if ! timeout 40 "$exe" -platform offscreen --self-test; then
    mv -f "$backup" "$exe"
    echo rollback > result
  else
    echo installed > result
  fi
else
  echo failed > result
fi
cd "$(dirname "$exe")"
exec "$exe" --tray
