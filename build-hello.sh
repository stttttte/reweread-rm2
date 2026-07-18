#!/bin/bash
# 交叉编译 hello-qt(armv7 / rM2)—— 在 amd64 容器里 source rm2 SDK 环境后 cmake
set -eo pipefail
docker run --rm --platform linux/amd64 \
  -v rm2_sdk:/opt/codex/rm2 \
  -v "$HOME/Desktop/reweread-rm2/hello-qt:/work" \
  -w /work \
  rm2build:py \
  bash -lc '
    set -eo pipefail
    ENV=$(ls /opt/codex/rm2/5.2.96/environment-setup-* | head -n1)
    echo "== source $ENV =="
    . "$ENV"
    echo "CXX=$CXX"
    echo "SYSROOT=${SDKTARGETSYSROOT:-?}"
    rm -rf build
    # Qt 交叉编译:优先用 SDK 的 qt-cmake(若有),否则 cmake + 工具链
    QTCMAKE=$(command -v qt-cmake || true)
    if [ -n "$QTCMAKE" ]; then
      echo "== 用 qt-cmake =="
      qt-cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    else
      echo "== 用 cmake(env-setup 已设工具链) =="
      cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    fi
    cmake --build build -j4
    echo "== 产物 =="
    file build/helloapp
  '
