@echo off
setlocal
set "SRC_DIR=%~dp0"
pushd "%SRC_DIR%"

where powershell.exe >nul 2>nul
if errorlevel 1 (
    echo ERROR: powershell.exe not found.
    popd
    exit /b 1
)

powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File "%SRC_DIR%packaging\windows\build_installer.ps1"
set "RESULT=%ERRORLEVEL%"

popd
if not "%RESULT%"=="0" (
    echo ERROR: Installer build failed.
    exit /b %RESULT%
)

echo Installer build completed successfully.
endlocal
