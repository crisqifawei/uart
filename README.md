# Uart Debug Assistant

基于 Qt Widgets 开发的跨平台串口调试助手，支持 Windows、Ubuntu/Linux 和 macOS。项目提供终端交互、HEX 收发、自动断帧、定时发送、文件发送、扩展命令、串口波形显示、日志记录和自动重连等功能。

当前版本：`1.0.4`

## Windows 安装包

适用于 64 位 Windows，无需预先安装 Qt，也不需要管理员权限。

- [下载 UartDebugAssistant-Setup-1.0.4.exe](dist/UartDebugAssistant-Setup-1.0.4.exe)
- [下载 UartDebugAssistant-Portable-1.0.4.zip](dist/UartDebugAssistant-Portable-1.0.4.zip)
- 默认安装目录：`%LOCALAPPDATA%\Programs\UartDebugAssistant`
- SHA256：`06522440D00520FCAA6EE6EEABDB08A2C56E9155CDD318DA04376F5A15609F6D`

安装向导支持简体中文和英文，可选择安装目录、开始菜单文件夹和桌面快捷方式，并提供标准卸载程序。当前安装包尚未进行代码签名，Windows SmartScreen 可能显示安全提示。

## macOS 安装包

适用于 macOS 12 及以上的 Intel 与 Apple Silicon（M 系列）Mac，无需安装 Qt。

- [下载 UartDebugAssistant-1.0.4-macOS-universal.dmg](https://github.com/crisqifawei/uart/releases/download/V1.0.4/UartDebugAssistant-1.0.4-macOS-universal.dmg)（通用版，推荐）
- [下载 UartDebugAssistant-1.0.4-macOS-intel.dmg](https://github.com/crisqifawei/uart/releases/download/V1.0.4/UartDebugAssistant-1.0.4-macOS-intel.dmg)（仅 Intel）

DMG 内附带「一键安装.command」：双击后会自动把应用安装到「应用程序」、清除下载隔离属性并启动，无需手动输入命令。若首次双击提示“来自身份不明的开发者”，右键点击脚本选择「打开」并确认一次即可。也可以直接把 `UartDebugAssistant.app` 拖入「应用程序」。

由于未进行 Apple 开发者公证，macOS Gatekeeper 对未签名/未公证应用会显示安全提示；一键安装脚本已处理首次启动的隔离属性问题。

## 软件界面

![输入图片说明](image.png)

## 主要功能

### 串口连接

- 自动扫描和刷新串口，显示端口描述与端口名
- 支持常用波特率以及自定义串口参数
- 支持 5/6/7/8 数据位、None/Even/Odd/Space/Mark 校验和 1/1.5/2 停止位
- 支持 DTR、RTS 输出及 RI、DSR、CTS 状态显示
- 支持启动时自动打开串口、设备断开检测和自动重连
- 可收藏并恢复整套串口与收发配置

### 接收与终端

- 普通接收和终端两种交互模式
- 支持文本、HEX、时间戳和自动断帧显示
- 终端模式支持直接键入、粘贴、退格、方向键、Home、End、Delete、Esc 和控制键发送
- 支持 ANSI 控制序列过滤及 `CR`、`LF`、退格、制表符处理
- 实时统计发送字节、接收字节和帧数
- 支持清空接收区、保存原始数据和将接收日志写入文件

### 数据发送

- 文本或 HEX 发送，支持 Enter 快速发送
- 可选 `None`、`LF`、`CR`、`CRLF` 行结束符
- 支持 `ADD8`、`XOR8` 校验脚本
- 支持发送内容本地回显及颜色设置
- 支持定时重复发送最近一帧
- 支持文件分包发送、进度显示和取消操作
- 扩展命令面板提供 20 组命令、循环发送及 JSON 配置导入导出

### 波形与界面

- UART 逻辑分析仪风格的 Start/Data/Parity/Stop 位波形显示
- 支持缩放、暂停、清除和帧计数
- 深色主题、高 DPI、多显示器和窄屏自适应布局
- 支持终端字体、窗口位置及常用选项持久化

## 开发环境

推荐使用 Qt `5.15` 和支持 C++11 的编译器。Qt 6 构建需要额外安装 `Core5Compat`。

工程使用以下 Qt 模块：

- `Core`
- `Gui`
- `Widgets`
- `SerialPort`
- Qt 6：`Core5Compat`

## 构建

### Windows

在 Qt Command Prompt 中运行，或确保 `qmake`、`mingw32-make` 和 `windeployqt` 已加入 `PATH`：

```bat
build_windows.bat
```

输出目录：

```text
build-windows-release\release\UartDebugAssistant.exe
```

脚本会以 Release 模式编译，并通过 `windeployqt` 部署 Qt 运行依赖。

### Ubuntu/Linux

安装 Qt 5 依赖：

```bash
sudo apt-get install qtbase5-dev qt5-qmake libqt5serialport5-dev libqt5svg5
chmod +x build_ubuntu.sh
./build_ubuntu.sh
```

Qt 6 构建还需要：

```bash
sudo apt-get install qt6-base-dev libqt6serialport6-dev qt6-5compat-dev qmake6
```

输出文件：

```text
build-ubuntu-release/UartDebugAssistant
```

如果当前用户没有串口访问权限，可加入 `dialout` 组，重新登录后生效：

```bash
sudo usermod -aG dialout "$USER"
```

### macOS

安装 Qt `5.15`，或安装带 `Core5Compat` 的 Qt 6，并确保 `qmake`、`make`、`macdeployqt`、`sips` 和 `iconutil` 可用：

```bash
chmod +x build_macos.sh
./build_macos.sh
```

构建 Intel 与 Apple Silicon 通用应用：

```bash
QMAKE_APPLE_DEVICE_ARCHS="x86_64 arm64" ./build_macos.sh
```

输出应用：

```text
build-macos-release/UartDebugAssistant.app
```

## 生成 Windows 安装包

需要 PowerShell、Qt `5.15.2` MinGW 工具链和 [Inno Setup 6](https://jrsoftware.org/isdl.php)。可使用以下命令安装 Inno Setup：

```powershell
winget install --id JRSoftware.InnoSetup -e
```

当前打包脚本默认使用：

```text
D:\Qt\5.15.2\mingw81_64
D:\Qt\Tools\mingw810_64\bin
```

Qt 安装在其他目录时，请先修改 `packaging/windows/build_installer.ps1` 中的 `$qtRoot` 和 `$mingwBin`。

执行：

```bat
build_windows_installer.bat
```

脚本会完成 Release 编译、Qt/MinGW 依赖收集、中文翻译生成和 Inno Setup 编译，输出：

```text
dist\UartDebugAssistant-Setup-1.0.4.exe
```

成功后控制台会显示安装包大小、负载文件数和 SHA256。

## 平台说明

- Windows 安装包当前仅支持 x64 兼容系统。
- 1.5 停止位仅在 Windows 上提供。
- macOS 串口列表使用 `cu.*` 设备并过滤 `tty.*` 设备。
- Qt 6 必须安装 `Core5Compat`，因为项目仍使用部分 Qt 5 兼容 API。
- `master` 分支保留基础例程，`main` 分支为当前软件代码分支。

## 项目结构

```text
MySerial.pro                         Qt qmake 工程文件
uart_interface.ui                   主界面
user_interaction.cpp                主界面交互逻辑
uart_core.cpp                       串口扫描、收发和日志逻辑
custom_send_panel.cpp               扩展命令面板
waveform_panel.cpp                  UART 波形面板
build_windows.bat                   Windows Release 构建
build_ubuntu.sh                     Ubuntu/Linux 构建
build_macos.sh                      macOS 应用构建
build_windows_installer.bat         Windows 安装包构建入口
packaging/windows/                  Inno Setup 配置和打包脚本
dist/                               Windows 安装包输出目录
```

## 许可证

本项目采用 [GNU General Public License v3.0](LICENSE)。
