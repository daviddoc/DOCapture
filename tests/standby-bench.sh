#!/bin/bash
# Linux, Qt 6.8+. Supply a checkout to compare older Standby implementations.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
src=${1:-"$here/.."}/src
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
# Retain the real session model, without a QWidget, renderer or desktop.
sed '/^class Canvas :/,$d' "$src/canvas.h" > "$tmp/canvas.h"
echo 'struct Canvas:CanvasSession{void resume(CanvasSession &&s){static_cast<CanvasSession&>(*this)=std::move(s);}};' >> "$tmp/canvas.h"
sed '/  bool compressed()const/i\  bool idle()const{return pending.isEmpty() \&\& pool.activeThreadCount()==0;}' "$src/standby.h" > "$tmp/standby.h"
g++ -std=c++20 -Os -DNDEBUG -DQT_NO_DEBUG -fPIC -I"$tmp" "$here/standby-bench.cpp" $(pkg-config --cflags --libs Qt6Widgets) -o "$tmp/bench"
for i in 1 2 3;do
  for mode in doc photo noise;do "$tmp/bench" "$mode";done
done
