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
version=$(cat "$build/version.txt")
[[ $version =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]
install -s -m755 "$out/usr/bin/DOCapture" "$build/DOCapture-${version}-linux-x86_64"
