#!/bin/bash
# macOS 构建脚本 - 串口调试助手
# 前置条件：安装 Qt 5.15 或带 Core5Compat 的 Qt 6，并让 qmake/macdeployqt 位于 PATH。
# Apple Silicon 与 Intel 通用包可设置：
#   QMAKE_APPLE_DEVICE_ARCHS="x86_64 arm64" ./build_macos.sh
# Intel 单架构包需先在 Rosetta 下安装 x86_64 Qt，并把其 bin 放到 PATH 前面：
#   PATH=/usr/local/opt/qt@6/bin:$PATH QMAKE_APPLE_DEVICE_ARCHS=x86_64 ./build_macos.sh

set -euo pipefail

BUILD_DIR="build-macos-release"
SRC_DIR="$(cd "$(dirname "$0")" && pwd)"
APP_VERSION="$(sed -nE 's/^VERSION[[:space:]]*=[[:space:]]*//p' "$SRC_DIR/MySerial.pro" | head -n 1)"
if [ -z "$APP_VERSION" ]; then
    echo "ERROR: VERSION not found in MySerial.pro"
    exit 1
fi
ICON_SOURCE="$SRC_DIR/logo_cartoon.png"
ICON_FILE="$SRC_DIR/logo.icns"
DIST_DIR="$SRC_DIR/dist"
DMG_STAGE="$BUILD_DIR/dmg-stage"
DMG_ARCH="${QMAKE_APPLE_DEVICE_ARCHS:-arm64}"
case "$DMG_ARCH" in
    "arm64") DMG_ARCH="arm64" ;;
    "x86_64") DMG_ARCH="intel" ;;
    "x86_64 arm64"|"arm64 x86_64") DMG_ARCH="universal" ;;
    *) DMG_ARCH="$(printf '%s' "$DMG_ARCH" | tr ' ' '_')" ;;
esac
DMG_NAME="UartDebugAssistant-${APP_VERSION}-macOS-${DMG_ARCH}.dmg"

for tool in qmake make macdeployqt lrelease codesign ditto hdiutil sips iconutil; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "ERROR: required tool not found: $tool"
        exit 1
    fi
done

if [ ! -f "$ICON_SOURCE" ]; then
    echo "ERROR: icon source not found: $ICON_SOURCE"
    exit 1
fi

ICONSET_DIR="$BUILD_DIR/UartDebugAssistant.iconset"
rm -rf "$BUILD_DIR"
mkdir -p "$ICONSET_DIR"

for size in 16 32 128 256 512; do
    sips -z "$size" "$size" "$ICON_SOURCE" --out "$ICONSET_DIR/icon_${size}x${size}.png" >/dev/null
    double=$((size * 2))
    sips -z "$double" "$double" "$ICON_SOURCE" --out "$ICONSET_DIR/icon_${size}x${size}@2x.png" >/dev/null
done
iconutil -c icns "$ICONSET_DIR" -o "$ICON_FILE"

cd "$BUILD_DIR"
QMAKE_ARGS=("$SRC_DIR/MySerial.pro" "CONFIG+=release")
if [ -n "${QMAKE_APPLE_DEVICE_ARCHS:-}" ]; then
    QMAKE_ARGS+=("QMAKE_APPLE_DEVICE_ARCHS=$QMAKE_APPLE_DEVICE_ARCHS")
fi
qmake "${QMAKE_ARGS[@]}"
make -j"$(sysctl -n hw.logicalcpu 2>/dev/null || echo 4)"
lrelease "$SRC_DIR/MySerial_zh_CN.ts" -qm UartDebugAssistant.app/Contents/MacOS/MySerial_zh_CN.qm
macdeployqt UartDebugAssistant.app -always-overwrite
codesign --force --deep --sign - UartDebugAssistant.app

rm -rf "$DMG_STAGE"
mkdir -p "$DMG_STAGE" "$DIST_DIR"
ditto UartDebugAssistant.app "$DMG_STAGE/UartDebugAssistant.app"
ln -s /Applications "$DMG_STAGE/Applications"
hdiutil create -volname "UartDebugAssistant ${APP_VERSION}" \
    -srcfolder "$DMG_STAGE" -ov -format UDZO \
    "$DIST_DIR/$DMG_NAME"
rm -rf "$DMG_STAGE"

echo "Build SUCCESS: $(pwd)/UartDebugAssistant.app"
echo "DMG SUCCESS: $DIST_DIR/$DMG_NAME"
