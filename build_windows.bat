@echo off
setlocal
REM ============================================
REM  Windows 构建脚本 - 串口调试助手
REM  用法: 在 Qt Command Prompt 中运行此脚本
REM  或确保 qmake、mingw32-make、windeployqt 在 PATH 中
REM ============================================

set "BUILD_DIR=build-windows-release"
set "SRC_DIR=%~dp0"
pushd "%SRC_DIR%"

echo ============================================
echo  Building UartDebugAssistant for Windows
echo ============================================

if exist "%BUILD_DIR%" rmdir /s /q "%BUILD_DIR%"
mkdir "%BUILD_DIR%"
cd "%BUILD_DIR%"

echo [1/3] Running qmake...
qmake "%SRC_DIR%MySerial.pro" CONFIG+=release
if %errorlevel% neq 0 (
    echo ERROR: qmake failed!
    pause
    exit /b 1
)

echo [2/3] Building...
mingw32-make -j%NUMBER_OF_PROCESSORS%
if %errorlevel% neq 0 (
    echo ERROR: Build failed!
    pause
    exit /b 1
)

echo [3/3] Deploying Qt dependencies...
if exist release\UartDebugAssistant.exe (
    windeployqt --release release\UartDebugAssistant.exe
    if %errorlevel% neq 0 (
        echo ERROR: windeployqt failed!
        popd
        pause
        exit /b 1
    )
    echo.
    echo ============================================
    echo  Build SUCCESS!
    echo  Output: %BUILD_DIR%\release\UartDebugAssistant.exe
    echo ============================================
) else (
    echo WARNING: Executable not found, check build output.
)

cd ..
popd
pause
endlocal
