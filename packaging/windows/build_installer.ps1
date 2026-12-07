param(
    [string]$Version = '1.0.3',
    [string]$QtRoot = 'C:\msys64\ucrt64',
    [string]$RuntimeBin = 'C:\msys64\ucrt64\bin'
)

$ErrorActionPreference = 'Stop'

try {
$rootDir = [System.IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
$buildDir = Join-Path $rootDir 'build-windows-release'
$releaseDir = Join-Path $buildDir 'release'
$workDir = Join-Path $rootDir 'package-windows'
$appDir = Join-Path $workDir 'app'
$distDir = Join-Path $rootDir 'dist'
$installerScript = Join-Path $PSScriptRoot 'UartDebugAssistant.iss'
$installerPath = Join-Path $distDir ("UartDebugAssistant-Setup-$Version.exe")
$portableZipPath = Join-Path $distDir ("UartDebugAssistant-Portable-$Version.zip")

# Qt 工具来自 $QtRoot\bin，编译器与运行时 DLL 来自 $RuntimeBin。
$binDir = Join-Path $QtRoot 'bin'
function Resolve-Tool {
    param([string[]]$Roots, [string[]]$Names)
    foreach ($root in $Roots) {
        foreach ($name in $Names) {
            $path = Join-Path $root $name
            if (Test-Path -LiteralPath $path -PathType Leaf) {
                return $path
            }
        }
    }
    throw "None of these tools were found in $($Roots -join ', ') : $($Names -join ', ')"
}

$qmake = Resolve-Tool -Roots @($binDir) -Names @('qmake6.exe', 'qmake.exe')
$make = Resolve-Tool -Roots @($RuntimeBin, $binDir) -Names @('mingw32-make.exe')
$lrelease = Resolve-Tool -Roots @($binDir) -Names @('lrelease.exe', 'lrelease-qt6.exe')
$windeployqt = Resolve-Tool -Roots @($binDir) -Names @('windeployqt.exe', 'windeployqt6.exe', 'windeployqt-qt6.exe')
if (-not (Test-Path -LiteralPath $installerScript -PathType Leaf)) {
    throw "Inno Setup script not found: $installerScript"
}
$languageFile = Join-Path $PSScriptRoot 'ChineseSimplified.isl'
if (-not (Test-Path -LiteralPath $languageFile -PathType Leaf)) {
    throw "Inno Setup language file not found: $languageFile"
}
if (Get-Process -Name UartDebugAssistant -ErrorAction SilentlyContinue) {
    throw 'Please close UartDebugAssistant before building the installer.'
}

if (Test-Path -LiteralPath $buildDir) {
    $fullBuildDir = [System.IO.Path]::GetFullPath($buildDir)
    if (-not $fullBuildDir.StartsWith($rootDir, [System.StringComparison]::OrdinalIgnoreCase)) {
        throw "Refusing to clear unexpected directory: $fullBuildDir"
    }
    [System.IO.Directory]::Delete($fullBuildDir, $true)
}
New-Item -ItemType Directory -Path $buildDir -Force | Out-Null

$env:Path = $binDir + ';' + $env:Path
& $qmake -o (Join-Path $buildDir 'Makefile') (Join-Path $rootDir 'MySerial.pro') 'CONFIG+=release'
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

& $windeployqt --release --no-translations --no-system-d3d-compiler --no-opengl-sw --dir $appDir (Join-Path $appDir 'UartDebugAssistant.exe')
if ($LASTEXITCODE -ne 0) { throw "windeployqt failed with exit code $LASTEXITCODE" }

$mingwRuntimeFiles = @('libgcc_s_seh-1.dll', 'libstdc++-6.dll', 'libwinpthread-1.dll')
foreach ($fileName in $mingwRuntimeFiles) {
    $sourcePath = Join-Path $RuntimeBin $fileName
    if (-not (Test-Path -LiteralPath $sourcePath -PathType Leaf)) {
        throw "Runtime dependency not found: $sourcePath"
    }
    Copy-Item -LiteralPath $sourcePath -Destination (Join-Path $appDir $fileName) -Force
}

foreach ($required in @('Qt6Core.dll', 'Qt6Gui.dll', 'Qt6Widgets.dll', 'Qt6SerialPort.dll', 'Qt6Svg.dll', 'Qt6Core5Compat.dll', 'platforms\qwindows.dll')) {
    if (-not (Test-Path -LiteralPath (Join-Path $appDir $required) -PathType Leaf)) {
        throw "Deployed file missing: $required"
    }
}

& $lrelease (Join-Path $rootDir 'MySerial_zh_CN.ts') -qm (Join-Path $appDir 'MySerial_zh_CN.qm')
if ($LASTEXITCODE -ne 0) { throw "lrelease failed with exit code $LASTEXITCODE" }

if (Test-Path -LiteralPath $portableZipPath) { Remove-Item -LiteralPath $portableZipPath -Force }
Compress-Archive -Path (Join-Path $appDir '*') -DestinationPath $portableZipPath -CompressionLevel Optimal
if (-not (Test-Path -LiteralPath $portableZipPath -PathType Leaf)) {
    throw "Portable archive not created: $portableZipPath"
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
$portable = Get-Item -LiteralPath $portableZipPath
$hash = Get-FileHash -LiteralPath $installerPath -Algorithm SHA256
$payloadFiles = @(Get-ChildItem -LiteralPath $appDir -Recurse -File)
$payloadBytes = ($payloadFiles | Measure-Object -Property Length -Sum).Sum
Write-Host ''
Write-Host 'Build SUCCESS'
Write-Host ("Installer     : {0} ({1} bytes)" -f $installer.FullName, $installer.Length)
Write-Host ("Portable      : {0} ({1} bytes)" -f $portable.FullName, $portable.Length)
Write-Host ("Payload files : {0}" -f $payloadFiles.Count)
Write-Host ("Payload size  : {0} bytes" -f $payloadBytes)
Write-Host ("SHA256        : {0}" -f $hash.Hash)
}
catch {
    Write-Output "::error::$($_.Exception.Message)"
    throw
}
