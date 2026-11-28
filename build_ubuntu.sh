#!/bin/bash
# ============================================
#  Ubuntu/Linux 构建脚本 - 串口调试助手
#
#  前置条件 (Ubuntu，推荐 Qt 5.15):
#    sudo apt-get install qtbase5-dev qt5-qmake libqt5serialport5-dev libqt5svg5
#    Qt 6 兼容构建还需要:
#    sudo apt-get install qt6-base-dev libqt6serialport6-dev qt6-5compat-dev qmake6
#
#  用法: chmod +x build_ubuntu.sh && ./build_ubuntu.sh
# ============================================

set -e

BUILD_DIR="build-ubuntu-release"
SRC_DIR="$(cd "$(dirname "$0")" && pwd)"

echo "============================================"
echo " Building UartDebugAssistant for Ubuntu/Linux"
echo "============================================"

# 自动检测 qmake
QMAKE_CMD=""
if command -v qmake &> /dev/null; then
    QMAKE_CMD="qmake"
elif command -v qmake6 &> /dev/null; then
    QMAKE_CMD="qmake6"
elif command -v qmake-qt5 &> /dev/null; then
    QMAKE_CMD="qmake-qt5"
else
    echo "ERROR: qmake not found! Please install Qt development packages:"
    echo "  Qt 5: sudo apt-get install qtbase5-dev qt5-qmake libqt5serialport5-dev libqt5svg5"
    echo "  Qt 6: sudo apt-get install qt6-base-dev libqt6serialport6-dev qt6-5compat-dev qmake6"
    exit 1
fi

echo "Using: $QMAKE_CMD"

rm -rf "$BUILD_DIR"
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

echo "[1/2] Running qmake..."
$QMAKE_CMD "$SRC_DIR/MySerial.pro" CONFIG+=release

echo "[2/2] Building..."
NPROC=$(nproc 2>/dev/null || echo 4)
make -j"$NPROC"

echo "[2/2] Building translations..."
LRELEASE=""
for candidate in "$(command -v lrelease6 || true)" "$(command -v lrelease || true)" /usr/lib/qt6/bin/lrelease; do
    if [ -n "$candidate" ] && [ -x "$candidate" ]; then
        LRELEASE="$candidate"
        break
    fi
done
if [ -n "$LRELEASE" ]; then
    "$LRELEASE" "$SRC_DIR/MySerial_zh_CN.ts" -qm MySerial_zh_CN.qm
else
    echo " WARNING: lrelease not found, translation file was not generated."
fi

echo ""
echo "============================================"
if [ -f "UartDebugAssistant" ]; then
    echo " Build SUCCESS!"
    echo " Output: $(pwd)/UartDebugAssistant"
    echo ""
    echo " 运行: ./UartDebugAssistant"
    echo " 注意: 可能需要串口权限: sudo usermod -aG dialout \$USER"
else
    echo " WARNING: Executable not found, check build output."
fi
echo "============================================"
