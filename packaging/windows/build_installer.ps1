param(
    [string]$Version = '1.0.2'
)

$ErrorActionPreference = 'Stop'

$rootDir = [System.IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
$buildDir = Join-Path $rootDir 'build-windows-release'
$releaseDir = Join-Path $buildDir 'release'
$workDir = Join-Path $rootDir 'package-windows'
$appDir = Join-Path $workDir 'app'
$distDir = Join-Path $rootDir 'dist'
$installerScript = Join-Path $PSScriptRoot 'UartDebugAssistant.iss'
$installerPath = Join-Path $distDir ("UartDebugAssistant-Setup-$Version.exe")

$qtRoot = 'D:\Qt\5.15.2\mingw81_64'
$qtBin = Join-Path $qtRoot 'bin'
$qtPlugins = Join-Path $qtRoot 'plugins'
$mingwBin = 'D:\Qt\Tools\mingw810_64\bin'
$qmake = Join-Path $qtBin 'qmake.exe'
$make = Join-Path $mingwBin 'mingw32-make.exe'
$lrelease = Join-Path $qtBin 'lrelease.exe'

foreach ($tool in @($qmake, $make)) {
    if (-not (Test-Path -LiteralPath $tool -PathType Leaf)) {
        throw "Required tool not found: $tool"
    }
}
if (-not (Test-Path -LiteralPath $installerScript -PathType Leaf)) {
    throw "Inno Setup script not found: $installerScript"
}
if (Get-Process -Name UartDebugAssistant -ErrorAction SilentlyContinue) {
    throw 'Please close UartDebugAssistant before building the installer.'
}

$env:Path = $mingwBin + ';' + $qtBin + ';' + $env:Path
& $qmake -o (Join-Path $buildDir 'Makefile') (Join-Path $rootDir 'MySerial.pro') -spec win32-g++ 'CONFIG+=release'
if ($LASTEXITCODE -ne 0) { throw "qmake failed with exit code $LASTEXITCODE" }
& $make -C $buildDir -j $env:NUMBER_OF_PROCESSORS release
if ($LASTEXITCODE -ne 0) { throw "mingw32-make failed with exit code $LASTEXITCODE" }

$sourceExe = Join-Path $releaseDir 'UartDebugAssistant.exe'
if (-not (Test-Path -LiteralPath $sourceExe -PathType Leaf)) {
    throw "Release executable not found: $sourceExe"
}

if (Test-Path -LiteralPath $workDir) {
    $fullWorkDir = [System.IO.Path]::GetFullPath($workDir)
    if (-not $fullWorkDir.StartsWith($rootDir, [System.StringComparison]::OrdinalIgnoreCase)) {
        throw "Refusing to clear unexpected directory: $fullWorkDir"
    }
    [System.IO.Directory]::Delete($fullWorkDir, $true)
}
New-Item -ItemType Directory -Path $appDir, $distDir -Force | Out-Null
Copy-Item -LiteralPath $sourceExe -Destination (Join-Path $appDir 'UartDebugAssistant.exe') -Force

$runtimeFiles = @(
    'Qt5Core.dll', 'Qt5Gui.dll', 'Qt5Widgets.dll', 'Qt5SerialPort.dll', 'Qt5Svg.dll',
    'libgcc_s_seh-1.dll', 'libstdc++-6.dll', 'libwinpthread-1.dll'
)
foreach ($fileName in $runtimeFiles) {
    $sourcePath = if ($fileName.StartsWith('Qt5')) { Join-Path $qtBin $fileName } else { Join-Path $mingwBin $fileName }
    if (-not (Test-Path -LiteralPath $sourcePath -PathType Leaf)) {
        throw "Runtime dependency not found: $sourcePath"
    }
    Copy-Item -LiteralPath $sourcePath -Destination (Join-Path $appDir $fileName) -Force
}

$plugins = @(
    @{ Group = 'platforms'; Name = 'qwindows.dll' },
    @{ Group = 'iconengines'; Name = 'qsvgicon.dll' },
    @{ Group = 'imageformats'; Name = 'qico.dll' },
    @{ Group = 'imageformats'; Name = 'qsvg.dll' }
)
foreach ($plugin in $plugins) {
    $targetPluginDir = Join-Path $appDir $plugin.Group
    New-Item -ItemType Directory -Path $targetPluginDir -Force | Out-Null
    $sourcePlugin = Join-Path (Join-Path $qtPlugins $plugin.Group) $plugin.Name
    if (-not (Test-Path -LiteralPath $sourcePlugin -PathType Leaf)) {
        throw "Qt plugin not found: $sourcePlugin"
    }
    Copy-Item -LiteralPath $sourcePlugin -Destination (Join-Path $targetPluginDir $plugin.Name) -Force
}

if (Test-Path -LiteralPath $lrelease -PathType Leaf) {
    & $lrelease (Join-Path $rootDir 'MySerial_zh_CN.ts') -qm (Join-Path $appDir 'MySerial_zh_CN.qm')
    if ($LASTEXITCODE -ne 0) { throw "lrelease failed with exit code $LASTEXITCODE" }
}

$isccCandidates = @(
    (Join-Path ${env:ProgramFiles(x86)} 'Inno Setup 6\ISCC.exe'),
    (Join-Path $env:ProgramFiles 'Inno Setup 6\ISCC.exe'),
    (Join-Path $env:LOCALAPPDATA 'Programs\Inno Setup 6\ISCC.exe')
)
$iscc = $isccCandidates | Where-Object { $_ -and (Test-Path -LiteralPath $_ -PathType Leaf) } | Select-Object -First 1
if (-not $iscc) {
    $command = Get-Command ISCC.exe -ErrorAction SilentlyContinue
    if ($command) { $iscc = $command.Source }
}
if (-not $iscc) {
    throw "Inno Setup 6 is required. Install it, then rerun build_windows_installer.bat. Command: winget install --id JRSoftware.InnoSetup -e"
}

& $iscc '/Qp' ("/DMyAppVersion=$Version") $installerScript
if ($LASTEXITCODE -ne 0) { throw "ISCC failed with exit code $LASTEXITCODE" }
if (-not (Test-Path -LiteralPath $installerPath -PathType Leaf)) {
    throw "Installer output not found: $installerPath"
}

$installer = Get-Item -LiteralPath $installerPath
$hash = Get-FileHash -LiteralPath $installerPath -Algorithm SHA256
$payloadFiles = @(Get-ChildItem -LiteralPath $appDir -Recurse -File)
$payloadBytes = ($payloadFiles | Measure-Object -Property Length -Sum).Sum
Write-Host ''
Write-Host 'Inno Setup installer build SUCCESS'
Write-Host ("Output        : {0}" -f $installer.FullName)
Write-Host ("Installer size: {0} bytes" -f $installer.Length)
Write-Host ("Payload files : {0}" -f $payloadFiles.Count)
Write-Host ("Payload size  : {0} bytes" -f $payloadBytes)
Write-Host ("SHA256        : {0}" -f $hash.Hash)
