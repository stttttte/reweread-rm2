#!/bin/bash
# 交叉编译 REweread(armv7 / rM2)—— 挂 QRCODEGEN,source rm2 SDK 环境后 cmake
set -eo pipefail
docker run --rm --platform linux/amd64 \
  -v rm2_sdk:/opt/codex/rm2 \
  -v "$HOME/Desktop/reweread-rm2/weread-qt:/work" \
  -v "$HOME/Desktop/reweread-rm2/downloads/qrcodegen:/qrcodegen" \
  -w /work \
  rm2build:py \
  bash -lc '
    set -eo pipefail
    ENV=$(ls /opt/codex/rm2/5.2.96/environment-setup-* | head -n1)
    . "$ENV"
    echo "CXX=$CXX"
    rm -rf build
    qt-cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DQRCODEGEN_SOURCE_DIR=/qrcodegen
    cmake --build build -j4 2>&1 | tail -60
    echo "== 产物 =="
    file build/rm_weread_qt
  '
