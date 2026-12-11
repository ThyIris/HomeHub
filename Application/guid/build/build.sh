#!/usr/bin/env bash
set -e

QT_CMAKE_BIN="$HOME/qt-cmake/bin/qt-cmake"
TOOLCHAIN_FILE="$HOME/qt-cmake/toolchainfile.cmake"
SYSROOT_USR="$HOME/qt-cmake/arm-buildroot-linux-gnueabihf/sysroot/usr"
SRC_DIR=".."
OBJECT_NAME="guid"
DEST_PATH="$HOME/nfsroot/rootfs/app"

"$QT_CMAKE_BIN" \
  -DCMAKE_TOOLCHAIN_FILE="$TOOLCHAIN_FILE" \
  -DCMAKE_PREFIX_PATH="$SYSROOT_USR" \
  "$SRC_DIR"

sleep 0.5

make -j"$(nproc)"

cp -f $OBJECT_NAME $DEST_PATH
