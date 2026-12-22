#include <QFontDialog>
#include <QFontDatabase>
#include <QDateTime>
#include <QTextStream>
#include <QMessageBox>
#include <QFileInfo>
#include <QInputDialog>
#include <QKeyEvent>
#include <QInputMethodEvent>
#include <QClipboard>
#include <QTextCursor>
#include <QIntValidator>
#include <QDesktopServices>
#include <QUrl>
#include <QDir>
#include <QTextBlock>
#include <QScreen>
#include <QWindow>
#include <QRegularExpression>
#include "uart_interaction.h"
#include "ui_uart_interface.h"

#ifdef Q_OS_WIN
#include <windows.h>
#include <dwmapi.h>
#endif


namespace UartNamespace {
serial::serial(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::serial),
    settings_("QtSerial", "UartDebugAssistant"){
  ui->setupUi(this);
  terminal_decoder_ = QTextCodec::codecForLocale()->makeDecoder();
  setWindowTitle(QString::fromUtf8("串口调试助手"));
  setWindowIcon(QIcon(":/logo/logo"));

  QFont terminalFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
  terminalFont.setPointSize(12);
  const QString savedTerminalFont = settings_.value("terminalFont").toString();
  if (!savedTerminalFont.isEmpty()) terminalFont.fromString(savedTerminalFont);
  ui->recvBrowser->setFont(terminalFont);
  ui->terminalSendEdit->setFont(terminalFont);

  setStyleSheet(QString::fromUtf8(R"QSS(
    QMainWindow, QWidget#centralWidget, QWidget#contentWidget {
      background: #1d2430;
      color: #d4d7dd;
      font-size: 14px;
    }
    QFrame#topBar {
      background: #192131;
      border-bottom: 1px solid #303847;
    }
    QScrollArea#sideScrollArea, QWidget#sideScrollContents, QFrame#sidePanel {
      background: #202731; border: none;
    }
    QFrame#terminalFrame { background: #242a35; border: 1px solid #303846; border-radius: 5px; }
    QFrame[frameShape="4"], QFrame[frameShape="5"] { color: #39414e; }
    QLabel { color: #d4d7dd; background: transparent; }
    QLabel#receiveTitle, QLabel#sendTitle { color: #f0f1f3; font-size: 15px; }
    QLabel#fileInfoLabel { color: #7ed7f5; font-size: 12px; }
    QLabel#receiveLogPathLabel {
      color: #8eddf6; background: #171d26; border: 1px solid #394657;
      border-radius: 4px; padding: 6px; font-size: 11px;
    }
    QPushButton#openLogFolderButton {
      color: #65d4f4; background: #252e3a; border: 1px solid #465466;
      min-height: 27px;
    }
    QComboBox, QLineEdit {
      min-height: 27px;
      background: #2c3340;
      color: #e0e2e6;
      border: 1px solid #343c4a;
      border-radius: 4px;
      padding: 0 10px;
      selection-background-color: #1678b8;
    }
    QComboBox:hover, QLineEdit:hover { border-color: #536071; }
    QComboBox:disabled, QLineEdit:disabled { color: #727a87; background: #272e39; }
    QComboBox QAbstractItemView { background: #2c3340; color: #e0e2e6; selection-background-color: #1678b8; border: 1px solid #475264; }
    QCheckBox { spacing: 9px; color: #d4d7dd; min-height: 22px; }
    QCheckBox:disabled { color: #747c88; }
    QCheckBox::indicator { width: 18px; height: 18px; border: 1px solid #7f8995; border-radius: 4px; background: #242b35; }
    QCheckBox::indicator:hover { border-color: #46c7fb; }
    QCheckBox::indicator:checked {
      background: #45c7fa;
      border-color: #45c7fa;
      image: url(:/logo/checkmark.svg);
    }
    QPushButton, QToolButton {
      color: #d8dbe0;
      background: #2b323e;
      border: 1px solid #353e4b;
      border-radius: 5px;
      min-height: 25px;
      padding: 0 8px;
    }
    QPushButton:hover, QToolButton:hover { background: #343d4a; border-color: #526071; }
    QPushButton:pressed, QToolButton:pressed { background: #222a35; }
    QPushButton:checked, QToolButton:checked { background: #147cb9; color: white; border-color: #147cb9; }
    QPushButton:disabled, QToolButton:disabled { color: #68717d; background: #252c36; }
    QPushButton#openPortButton { background: #078a0b; color: white; border: 1px solid #07980e; font-size: 15px; }
    QPushButton#openPortButton:hover { background: #0aa512; }
    QPushButton#saveDataButton, QPushButton#clearTextButton, QPushButton#customSendButton {
      color: #65d4f4; background: transparent; border: none; font-weight: normal;
    }
    QPushButton#sendFileButton { color: #d4d7dd; background: transparent; border: none; text-align: left; padding-left: 0; }
    QPushButton#sendButton { color: #d4d7dd; padding: 0; }
    QToolButton#fontToolButton, QToolButton#waveToolButton, QToolButton#customToolButton,
    QToolButton#helpToolButton, QToolButton#smileToolButton, QToolButton#refreshButton {
      background: transparent; border: none; color: #e2e5ea; font-size: 25px; min-width: 32px; min-height: 38px; padding: 0;
    }
    QToolButton#fontToolButton { color: #58cef6; }
    QToolButton#refreshButton { font-size: 27px; }
    QToolButton#refreshPortButton {
      background: transparent; border: none; color: #65d4f4;
      font-size: 17px; min-width: 24px; max-width: 24px;
      min-height: 24px; max-height: 24px; padding: 0;
    }
    QToolButton#refreshPortButton:hover { color: #8ee6ff; }
    QToolButton#refreshPortButton:disabled { color: #68717d; }
    QToolButton#signalCollapseButton, QToolButton#scriptCollapseButton, QToolButton#sendScriptCollapseButton {
      min-width: 19px; max-width: 19px; min-height: 19px; max-height: 19px; padding: 0;
    }
    QToolButton#favoriteButton, QToolButton#breakHelpButton, QToolButton#receiveScriptEditButton,
    QToolButton#terminalEditButton { min-width: 28px; max-width: 28px; padding: 0; }
    QToolButton#riButton, QToolButton#dsrButton, QToolButton#ctsButton, QToolButton#dtrButton, QToolButton#rtsButton {
      min-height: 23px; max-height: 23px; padding: 0 8px; color: #8c949f;
    }
    QToolButton#riButton:checked, QToolButton#dsrButton:checked, QToolButton#ctsButton:checked,
    QToolButton#dtrButton:checked, QToolButton#rtsButton:checked { color: white; background: #147cb9; }
    QTextBrowser#recvBrowser {
      background: #242a35;
      color: #d0d2d6;
      border: none;
      padding: 11px;
      selection-background-color: #176aa0;
    }
    QFrame#terminalSendFrame { background: #202731; border-top: 1px solid #39414e; }
    QLabel#terminalSendLabel { color: #eef1f5; font-size: 15px; font-weight: bold; }
    QLineEdit#terminalSendEdit {
      min-height: 34px; background: #171d26; color: #f0f2f5;
      border: 1px solid #4a5668; border-radius: 5px; padding: 0 12px;
      font-size: 14px;
    }
    QLineEdit#terminalSendEdit:focus { border: 1px solid #45c7fa; }
    QPushButton#terminalSendButton {
      min-width: 86px; min-height: 34px; background: #078a0b; color: white;
      border: 1px solid #0aa512; border-radius: 5px; font-size: 15px; font-weight: bold;
    }
    QPushButton#terminalSendButton:hover { background: #0aa512; }
    QPushButton#terminalSendButton:pressed { background: #067309; }
    QScrollBar:vertical { background: #242a35; width: 12px; margin: 0; }
    QScrollBar::handle:vertical { background: #8b929d; min-height: 28px; border-radius: 5px; margin: 2px; }
    QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
    QProgressBar { background: #2b323e; border: 1px solid #3c4553; border-radius: 3px; max-height: 7px; }
    QProgressBar::chunk { background: #3fc6f4; border-radius: 3px; }
    QStatusBar { background: #1c2330; color: #d8dbe0; border-top: 1px solid #39414e; min-height: 27px; }
    QStatusBar QLabel { color: #d8dbe0; padding: 0 6px; }
    QStatusBar QPushButton { color: #69d4f1; background: transparent; border: none; }
  )QSS"));

#ifdef Q_OS_WIN
  HWND hwnd = (HWND)this->winId();
  COLORREF captionColor = RGB(0x19, 0x21, 0x31);
  COLORREF textColor = RGB(0xe8, 0xea, 0xee);
  DwmSetWindowAttribute(hwnd, 35, &captionColor, sizeof(captionColor));
  DwmSetWindowAttribute(hwnd, 36, &textColor, sizeof(textColor));
#endif

  uart_core_ = new Uartcore(this);
  refreshPortList();

#if !defined(Q_OS_WIN)
  const int oneAndHalfStopIndex = ui->stopBitsComboBox->findText("1.5");
  if (oneAndHalfStopIndex >= 0) ui->stopBitsComboBox->removeItem(oneAndHalfStopIndex);
#endif

  ui->baudComboBox->setCurrentIndex(9); // 115200
  connect(uart_core_, &Uartcore::UartDataReadReadySignal,
          this, &serial::ReadUartData);
  connect(uart_core_, &Uartcore::SerialErrorSignal,
          this, &serial::handleSerialError);
  connect(uart_core_, &Uartcore::ReceiveLogErrorSignal, this, [this](const QString &message) {
    ui->saveReceiveCheckBox->setChecked(false);
    QMessageBox::warning(this, QString::fromUtf8("接收日志"), message);
  });
  connect(uart_core_, &Uartcore::ReceiveOverflowSignal, this, [this](int droppedBytes) {
    ui->statusBar->showMessage(
        QString::fromUtf8("接收缓冲区已满，丢弃 %1 字节").arg(droppedBytes), 4000);
  });

  // 初始化显示定时器：聚合碎片数据，50ms 内的数据合并后一次性显示
  display_timer_ = new QTimer(this);
  display_timer_->setSingleShot(true);
  connect(display_timer_, &QTimer::timeout, this, &serial::onDisplayTimerTimeout);

  // 初始化定时自动发送定时器
  auto_send_timer_ = new QTimer(this);
  connect(auto_send_timer_, &QTimer::timeout, this, &serial::onAutoSendTimerTimeout);

  // 初始化文件分包发送定时器
  file_send_timer_ = new QTimer(this);
  connect(file_send_timer_, &QTimer::timeout, this, &serial::onFileSendTimerTimeout);

  serial_monitor_timer_ = new QTimer(this);
  serial_monitor_timer_->setInterval(400);
  connect(serial_monitor_timer_, &QTimer::timeout, this, [this]() {
    if (is_the_serial_port_open_) {
      if (!uart_core_->isOpen()) {
        handleSerialError(QSerialPort::ResourceError, QString::fromUtf8("串口设备已断开"));
        return;
      }
      bool portExists = false;
      for (const QSerialPortInfo &info : QSerialPortInfo::availablePorts()) {
        if (info.portName().compare(last_port_name_, Qt::CaseInsensitive) == 0) {
          portExists = true;
          break;
        }
      }
      if (!portExists) {
        ++missing_port_polls_;
        if (missing_port_polls_ >= 3) {
          handleSerialError(QSerialPort::DeviceNotFoundError, QString::fromUtf8("串口设备已移除"));
        }
        return;
      }
      missing_port_polls_ = 0;
      updateLineSignals();
    } else if (auto_open_pending_ && !reconnect_timer_->isActive()) {
      attemptAutomaticOpen();
    }
  });

  reconnect_timer_ = new QTimer(this);
  reconnect_timer_->setInterval(1500);
  connect(reconnect_timer_, &QTimer::timeout, this, &serial::attemptAutomaticOpen);

  StatusBarInitialization();

  ui->dataBitsComboBox->setCurrentText("8");
  ui->parityComboBox->setCurrentText("None");
  ui->stopBitsComboBox->setCurrentText("1");
  ui->receiveScriptComboBox->setCurrentText("Add Timestamp");
  ui->sendScriptComboBox->setCurrentText("None");
  ui->recvBrowser->document()->setMaximumBlockCount(10000);
  ui->breakFrameLineEdit->setValidator(new QIntValidator(1, 60000, ui->breakFrameLineEdit));
  ui->recvBrowser->setFocusPolicy(Qt::StrongFocus);
  ui->recvBrowser->setAttribute(Qt::WA_InputMethodEnabled, true);
  ui->recvBrowser->installEventFilter(this);
  ui->recvBrowser->viewport()->installEventFilter(this);
  ui->riButton->setAttribute(Qt::WA_TransparentForMouseEvents);
  ui->dsrButton->setAttribute(Qt::WA_TransparentForMouseEvents);
  ui->ctsButton->setAttribute(Qt::WA_TransparentForMouseEvents);
  ui->dtrButton->setEnabled(false);
  ui->rtsButton->setEnabled(false);

  custom_send_panel_ = new CustomSendPanel;
  custom_send_dock_ = new QDockWidget(QString::fromUtf8("扩展命令"), this);
  custom_send_dock_->setWidget(custom_send_panel_);
  custom_send_dock_->setAllowedAreas(Qt::RightDockWidgetArea | Qt::BottomDockWidgetArea);
  const QScreen *initialScreen = QGuiApplication::primaryScreen();
  const bool compactScreen = initialScreen && initialScreen->availableGeometry().width() < 1200;
  addDockWidget(compactScreen ? Qt::BottomDockWidgetArea : Qt::RightDockWidgetArea,
                custom_send_dock_);
  custom_send_dock_->hide();
  connect(custom_send_panel_, &CustomSendPanel::sendData, this, &serial::onCustomSendData);
  connect(custom_send_dock_, &QDockWidget::visibilityChanged, [this](bool visible) {
    ui->customSendButton->setChecked(visible);
  });

  waveform_panel_ = new WaveformPanel;
  waveform_dock_ = new QDockWidget(QString::fromUtf8("波形显示"), this);
  waveform_dock_->setWidget(waveform_panel_);
  waveform_dock_->setAllowedAreas(Qt::BottomDockWidgetArea | Qt::TopDockWidgetArea | Qt::RightDockWidgetArea);
  addDockWidget(Qt::BottomDockWidgetArea, waveform_dock_);
  waveform_dock_->hide();

  setupFunctionalConnections();
  restoreFavoriteSettings();
  updateTimestampMode();
  updateTerminalModeUi();
  uart_core_->setSaveReceivedData(ui->saveReceiveCheckBox->isChecked());
  updateReceiveLogUi();
  serial_monitor_timer_->start();

  QScreen *screen = QGuiApplication::primaryScreen();
  if (screen) {
    const QRect available = screen->availableGeometry();
    setMinimumSize(qMin(720, qMax(360, available.width() - 32)),
                   qMin(420, qMax(320, available.height() - 32)));
    const QByteArray savedGeometry = settings_.value("window/geometry").toByteArray();
    if (savedGeometry.isEmpty()) {
      resize(qMin(1080, available.width() * 9 / 10),
             qMin(640, available.height() * 9 / 10));
      move(available.center() - rect().center());
    } else {
      restoreGeometry(savedGeometry);
    }
    fitWindowToAvailableScreen(screen);
  }

  QTimer::singleShot(0, this, [this]() {
    if (windowHandle()) {
      connect(windowHandle(), &QWindow::screenChanged, this,
              [this](QScreen *newScreen) { fitWindowToAvailableScreen(newScreen); });
    }
    fitWindowToAvailableScreen();
    if (ui->autoOpenCheckBox->isChecked()) attemptAutomaticOpen();
  });
}

void serial::setupFunctionalConnections() {
  // 不依赖 connectSlotsByName：终端相关按钮全部显式连接，避免改名或生成代码差异导致点击失效。
  disconnect(ui->fontToolButton, nullptr, this, nullptr);
  disconnect(ui->waveToolButton, nullptr, this, nullptr);
  disconnect(ui->customToolButton, nullptr, this, nullptr);
  disconnect(ui->helpToolButton, nullptr, this, nullptr);
  disconnect(ui->smileToolButton, nullptr, this, nullptr);
  disconnect(ui->refreshButton, nullptr, this, nullptr);
  disconnect(ui->refreshPortButton, nullptr, this, nullptr);
  disconnect(ui->openPortButton, nullptr, this, nullptr);
  disconnect(ui->saveDataButton, nullptr, this, nullptr);
  disconnect(ui->clearTextButton, nullptr, this, nullptr);
  disconnect(ui->customSendButton, nullptr, this, nullptr);
  disconnect(ui->sendFileButton, nullptr, this, nullptr);
  disconnect(ui->sendButton, nullptr, this, nullptr);
  disconnect(ui->terminalSendButton, nullptr, this, nullptr);
  disconnect(ui->openLogFolderButton, nullptr, this, nullptr);

  connect(ui->fontToolButton, &QToolButton::clicked,
          this, &serial::on_actionPreferences_triggered);
  connect(ui->waveToolButton, &QToolButton::clicked,
          this, &serial::on_actionWaveform_triggered);
  connect(ui->customToolButton, &QToolButton::clicked,
          this, &serial::on_actionCustomSend_triggered);
  connect(ui->helpToolButton, &QToolButton::clicked, this, [this]() {
    QMessageBox::information(this, QString::fromUtf8("使用帮助"), QString::fromUtf8(
      "<b>串口操作</b><br>选择端口和参数后点击打开；DTR/RTS 可直接控制输出线路，RI/DSR/CTS 显示输入线路状态。<br><br>"
      "<b>发送数据</b><br>普通模式：在右侧底部发送框输入并按 Enter 或点击“发送”。终端模式：发送框自动隐藏，点击终端后直接键盘输入并按 Enter。<br><br>"
      "<b>自动断帧</b><br>接收数据在指定的静默时间后作为一帧显示并计数。<br><br>"
      "<b>自动功能</b><br>自动打开串口用于启动后或设备出现时建立连接；自动重连只用于异常断开后恢复连接。"));
  });
  connect(ui->smileToolButton, &QToolButton::clicked,
          this, &serial::on_actionAboutInfo_triggered);
  connect(ui->refreshButton, &QToolButton::clicked,
          this, &serial::on_refreshButton_clicked);
  connect(ui->refreshPortButton, &QToolButton::clicked,
          this, &serial::on_refreshButton_clicked);
  connect(ui->openPortButton, &QPushButton::clicked,
          this, &serial::on_openPortButton_clicked);
  connect(ui->saveDataButton, &QPushButton::clicked,
          this, &serial::on_saveDataButton_clicked);
  connect(ui->clearTextButton, &QPushButton::clicked,
          this, &serial::on_clearTextButton_clicked);
  connect(ui->customSendButton, &QPushButton::clicked,
          this, &serial::on_customSendButton_clicked);
  connect(ui->sendFileButton, &QPushButton::clicked,
          this, &serial::on_sendFileButton_clicked);
  connect(ui->sendButton, &QPushButton::clicked,
          this, &serial::on_sendButton_clicked);
  connect(ui->terminalSendButton, &QPushButton::clicked,
          this, &serial::sendVisibleTerminalInput);
  connect(ui->terminalSendEdit, &QLineEdit::returnPressed,
          this, &serial::sendVisibleTerminalInput);
  connect(ui->openLogFolderButton, &QPushButton::clicked,
          this, &serial::openReceiveLogDirectory);

  auto setupCollapse = [this](QToolButton *button, const QList<QWidget *> &widgets) {
    connect(button, &QToolButton::clicked, this, [button, widgets]() {
      const bool show = !widgets.first()->isVisible();
      for (QWidget *widget : widgets) widget->setVisible(show);
      button->setText(show ? QString::fromUtf8("−") : QString::fromUtf8("+"));
    });
  };

  setupCollapse(ui->signalCollapseButton,
                {ui->riButton, ui->dsrButton, ui->ctsButton, ui->dtrButton, ui->rtsButton});
  setupCollapse(ui->scriptCollapseButton,
                {ui->receiveScriptLabel, ui->receiveScriptComboBox, ui->receiveScriptEditButton});
  setupCollapse(ui->sendScriptCollapseButton,
                {ui->sendScriptLabel, ui->sendScriptComboBox, ui->sendButton});

  connect(ui->saveReceiveCheckBox, &QCheckBox::toggled, this, [this](bool enabled) {
    uart_core_->setSaveReceivedData(enabled);
    updateReceiveLogUi();
    if (enabled && is_the_serial_port_open_) {
      ui->statusBar->showMessage(
          QString::fromUtf8("接收日志已启用：") + uart_core_->receiveLogFilePath(), 5000);
    }
  });
  connect(ui->breakFrameCheckBox, &QCheckBox::toggled, this, [this](bool enabled) {
    ui->breakFrameLineEdit->setEnabled(enabled);
    ui->breakMsLabel->setEnabled(enabled);
  });
  connect(ui->breakHelpButton, &QToolButton::clicked, this, [this]() {
    QMessageBox::information(this, QString::fromUtf8("自动断帧"),
      QString::fromUtf8("启用后，每次收到数据都会重新计时；线路持续静默达到设定毫秒数时，缓存数据作为一帧显示并计数。"));
  });
  connect(ui->receiveScriptComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
          this, [this](int) { updateTimestampMode(); });
  connect(ui->receiveScriptEditButton, &QToolButton::clicked, this, [this]() {
    bool ok = false;
    const QString format = QInputDialog::getText(
        this, QString::fromUtf8("时间戳格式"),
        QString::fromUtf8("Qt 日期时间格式："), QLineEdit::Normal,
        timestamp_format_, &ok);
    if (ok && !format.trimmed().isEmpty()) {
      timestamp_format_ = format.trimmed();
      settings_.setValue("timestampFormat", timestamp_format_);
    }
  });
  connect(ui->favoriteButton, &QToolButton::clicked,
          this, &serial::saveFavoriteSettings);

  connect(ui->dtrButton, &QToolButton::toggled, this, [this](bool enabled) {
    if (!is_the_serial_port_open_) return;
    if (!uart_core_->setDataTerminalReady(enabled)) {
      QSignalBlocker blocker(ui->dtrButton);
      ui->dtrButton->setChecked(dtr_state_);
      PromptBoxOutputText(QString::fromUtf8("当前串口不支持设置 DTR"));
      return;
    }
    dtr_state_ = enabled;
  });
  connect(ui->rtsButton, &QToolButton::toggled, this, [this](bool enabled) {
    if (!is_the_serial_port_open_) return;
    if (!uart_core_->setRequestToSend(enabled)) {
      QSignalBlocker blocker(ui->rtsButton);
      ui->rtsButton->setChecked(rts_state_);
      PromptBoxOutputText(QString::fromUtf8("当前串口不支持设置 RTS"));
      return;
    }
    rts_state_ = enabled;
  });

  connect(ui->terminalEditButton, &QToolButton::clicked, this, [this]() {
    const QStringList endings = {"None", "LF", "CR", "CRLF"};
    bool ok = false;
    const QString selected = QInputDialog::getItem(
        this, QString::fromUtf8("终端行结束符"),
        QString::fromUtf8("按 Enter 发送时追加："), endings,
        qMax(0, endings.indexOf(terminal_line_ending_)), false, &ok);
    if (ok) {
      terminal_line_ending_ = selected;
      settings_.setValue("lineEnding", terminal_line_ending_);
      ui->terminalEditButton->setToolTip(QString::fromUtf8("当前行结束符: ") + selected);
    }
  });
  connect(ui->sendStringDisplayCheckBox, &QCheckBox::toggled,
          ui->sendColorComboBox, &QComboBox::setEnabled);
  connect(ui->checkBox_5, &QCheckBox::toggled, this, [this](bool) {
    terminal_input_text_.clear();
    terminal_escape_buffer_.clear();
    delete terminal_decoder_;
    terminal_decoder_ = QTextCodec::codecForLocale()->makeDecoder();
    terminal_overwrite_mode_ = false;
    terminal_line_start_ = true;
    terminal_prefix_len_ = 0;
    updateTerminalModeUi();
  });
  connect(ui->hexSendCheckBox, &QCheckBox::toggled, this, [this](bool enabled) {
    ui->terminalSendEdit->setPlaceholderText(
        enabled ? QString::fromUtf8("输入 HEX 字节，例如 AA 55 或 AA55，按 Enter 发送")
                : QString::fromUtf8("输入要发送的内容，按 Enter 或点击发送"));
  });
  connect(ui->autoOpenCheckBox, &QCheckBox::toggled, this, [this](bool enabled) {
    auto_open_pending_ = enabled && !is_the_serial_port_open_;
    if (auto_open_pending_) {
      last_port_display_ = ui->portComboBox->currentText();
      last_port_name_ = selectedPortName();
      attemptAutomaticOpen();
    } else if (!reconnect_pending_) {
      reconnect_timer_->stop();
    }
  });
  connect(ui->autoReconnectCheckBox, &QCheckBox::toggled, this, [this](bool enabled) {
    if (!enabled) {
      reconnect_pending_ = false;
      if (!auto_open_pending_) reconnect_timer_->stop();
    } else if (!is_the_serial_port_open_ && !last_port_name_.isEmpty()) {
      reconnect_pending_ = true;
      attemptAutomaticOpen();
    }
  });

  ui->waveToolButton->setCheckable(true);
  ui->customToolButton->setCheckable(true);
  connect(waveform_dock_, &QDockWidget::visibilityChanged,
          ui->waveToolButton, &QToolButton::setChecked);
  connect(custom_send_dock_, &QDockWidget::visibilityChanged,
          ui->customToolButton, &QToolButton::setChecked);

  ui->breakFrameLineEdit->setEnabled(ui->breakFrameCheckBox->isChecked());
  ui->breakMsLabel->setEnabled(ui->breakFrameCheckBox->isChecked());
  ui->sendColorComboBox->setEnabled(ui->sendStringDisplayCheckBox->isChecked());
  ui->terminalEditButton->setToolTip(QString::fromUtf8("当前行结束符: ") + terminal_line_ending_);
}

bool serial::eventFilter(QObject *watched, QEvent *event) {
  const bool isTerminal = watched == ui->recvBrowser || watched == ui->recvBrowser->viewport();
  if (!isTerminal || !ui->checkBox_5->isChecked()) {
    return QMainWindow::eventFilter(watched, event);
  }

  if (event->type() == QEvent::InputMethod) {
    QInputMethodEvent *inputEvent = static_cast<QInputMethodEvent *>(event);
    const QString text = inputEvent->commitString();
    if (text.isEmpty()) return false;
    sendTerminalBytes(text.toLocal8Bit(), text);
    return true;
  }

  if (event->type() != QEvent::KeyPress) {
    return QMainWindow::eventFilter(watched, event);
  }

  QKeyEvent *keyEvent = static_cast<QKeyEvent *>(event);
  const Qt::KeyboardModifiers modifiers = keyEvent->modifiers();
  if (keyEvent->matches(QKeySequence::Copy) && ui->recvBrowser->textCursor().hasSelection()) {
    return QMainWindow::eventFilter(watched, event);
  }
  if (keyEvent->matches(QKeySequence::SelectAll)) {
    return QMainWindow::eventFilter(watched, event);
  }
  if (keyEvent->matches(QKeySequence::Paste)) {
    const QString text = QApplication::clipboard()->text();
    if (!text.isEmpty()) sendTerminalBytes(text.toLocal8Bit(), text);
    return true;
  }

  if (keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter) {
    const QByteArray ending = lineEndingBytes();
    if (ending.isEmpty()) {
      ui->statusBar->showMessage(
          QString::fromUtf8("终端行结束符为 None，Enter 未发送数据"), 2500);
    } else {
      sendTerminalBytes(ending, "\n");
    }
    return true;
  }

  if (keyEvent->key() == Qt::Key_Backspace) {
    if (sendTerminalBytes(QByteArray(1, static_cast<char>(0x7f))) &&
        ui->sendStringDisplayCheckBox->isChecked()) {
      ui->recvBrowser->moveCursor(QTextCursor::End);
      QTextCursor cursor = ui->recvBrowser->textCursor();
      if (cursor.positionInBlock() > 0) cursor.deletePreviousChar();
      ui->recvBrowser->setTextCursor(cursor);
    }
    return true;
  }

  QByteArray special;
  switch (keyEvent->key()) {
    case Qt::Key_Up: special = "\x1b[A"; break;
    case Qt::Key_Down: special = "\x1b[B"; break;
    case Qt::Key_Right: special = "\x1b[C"; break;
    case Qt::Key_Left: special = "\x1b[D"; break;
    case Qt::Key_Home: special = "\x1b[H"; break;
    case Qt::Key_End: special = "\x1b[F"; break;
    case Qt::Key_Delete: special = "\x1b[3~"; break;
    case Qt::Key_Escape: special = "\x1b"; break;
    default: break;
  }
  if (!special.isEmpty()) {
    sendTerminalBytes(special);
    return true;
  }

  if ((modifiers & Qt::ControlModifier) &&
      keyEvent->key() >= Qt::Key_A && keyEvent->key() <= Qt::Key_Z) {
    const char control = static_cast<char>(keyEvent->key() - Qt::Key_A + 1);
    sendTerminalBytes(QByteArray(1, control));
    return true;
  }

  if (!(modifiers & (Qt::AltModifier | Qt::MetaModifier)) && !keyEvent->text().isEmpty()) {
    sendTerminalBytes(keyEvent->text().toLocal8Bit(), keyEvent->text());
    return true;
  }
  return QMainWindow::eventFilter(watched, event);
}

void serial::updateTimestampMode() {
  show_timestamp_ = ui->receiveScriptComboBox->currentText() == "Add Timestamp";
  ui->receiveScriptEditButton->setEnabled(show_timestamp_);
}

void serial::updateTerminalModeUi() {
  const bool terminalMode = ui->checkBox_5->isChecked();
  ui->terminalSendFrame->setVisible(!terminalMode);
  ui->hexRecvCheckBox->setEnabled(!terminalMode);
  ui->breakFrameCheckBox->setEnabled(!terminalMode);
  ui->breakFrameLineEdit->setEnabled(!terminalMode && ui->breakFrameCheckBox->isChecked());
  ui->breakMsLabel->setEnabled(!terminalMode && ui->breakFrameCheckBox->isChecked());
  ui->hexSendCheckBox->setEnabled(!terminalMode);
  ui->sendScriptLabel->setEnabled(!terminalMode);
  ui->sendScriptComboBox->setEnabled(!terminalMode);
  ui->sendButton->setEnabled(!terminalMode);

  if (terminalMode) {
    ui->recvBrowser->setToolTip(QString::fromUtf8(
        "终端模式：点击此处后直接键盘输入；字符会立即发往串口，Enter 发送所选行结束符"));
    ui->recvBrowser->setFocus();
    ui->statusBar->showMessage(
        QString::fromUtf8("终端模式：点击右侧终端直接输入，发送框已隐藏"), 3000);
  } else {
    ui->recvBrowser->setToolTip(QString());
    ui->terminalSendEdit->setFocus();
  }
}

void serial::updateReceiveLogUi() {
  const bool enabled = ui->saveReceiveCheckBox->isChecked();
  const QString path = uart_core_->receiveLogFilePath();
  if (!enabled) {
    ui->receiveLogPathLabel->setText(QString::fromUtf8("日志文件：未启用"));
    ui->receiveLogPathLabel->setToolTip(QString());
    setWindowTitle(QString::fromUtf8("串口调试助手"));
    return;
  }

  if (path.isEmpty()) {
    const QString directory = uart_core_->receiveLogDirectory();
    ui->receiveLogPathLabel->setText(
        QString::fromUtf8("日志目录：\n") + directory +
        QString::fromUtf8("\n打开串口后自动创建文件"));
    ui->receiveLogPathLabel->setToolTip(directory);
    setWindowTitle(QString::fromUtf8("串口调试助手 — 日志待创建"));
    return;
  }

  ui->receiveLogPathLabel->setText(QString::fromUtf8("日志文件：\n") + path);
  ui->receiveLogPathLabel->setToolTip(path);
  setWindowTitle(QString::fromUtf8("串口调试助手 — 日志：") + QFileInfo(path).fileName());
}

void serial::openReceiveLogDirectory() {
  const QString directoryPath = uart_core_->receiveLogDirectory();
  QDir directory(directoryPath);
  if (!directory.exists() && !QDir().mkpath(directoryPath)) {
    QMessageBox::warning(this, QString::fromUtf8("接收日志"),
                         QString::fromUtf8("无法创建日志目录：") + directoryPath);
    return;
  }
  if (!QDesktopServices::openUrl(QUrl::fromLocalFile(directory.absolutePath()))) {
    QMessageBox::warning(this, QString::fromUtf8("接收日志"),
                         QString::fromUtf8("无法打开日志目录：") + directory.absolutePath());
  }
}

QByteArray serial::filterTerminalControlSequences(const QByteArray &data) {
  const QByteArray input = terminal_escape_buffer_ + data;
  terminal_escape_buffer_.clear();
  QByteArray output;
  output.reserve(input.size());

  int index = 0;
  while (index < input.size()) {
    const unsigned char value = static_cast<unsigned char>(input[index]);
    if (value == 0x1b) {
      if (index + 1 >= input.size()) {
        terminal_escape_buffer_ = input.mid(index);
        break;
      }
      const unsigned char type = static_cast<unsigned char>(input[index + 1]);
      if (type == '[') {
        int end = index + 2;
        while (end < input.size()) {
          const unsigned char current = static_cast<unsigned char>(input[end]);
          if (current >= 0x40 && current <= 0x7e) break;
          ++end;
        }
        if (end >= input.size()) {
          terminal_escape_buffer_ = input.mid(index);
          break;
        }
        index = end + 1;
        continue;
      }
      if (type == ']') {
        int end = index + 2;
        bool complete = false;
        while (end < input.size()) {
          const unsigned char current = static_cast<unsigned char>(input[end]);
          if (current == 0x07) {
            ++end;
            complete = true;
            break;
          }
          if (current == 0x1b && end + 1 < input.size() && input[end + 1] == '\\') {
            end += 2;
            complete = true;
            break;
          }
          ++end;
        }
        if (!complete) {
          terminal_escape_buffer_ = input.mid(index);
          break;
        }
        index = end;
        continue;
      }
      index += 2;
      continue;
    }
    if (value == 0x9b) {
      int end = index + 1;
      while (end < input.size()) {
        const unsigned char current = static_cast<unsigned char>(input[end]);
        if (current >= 0x40 && current <= 0x7e) break;
        ++end;
      }
      if (end >= input.size()) {
        terminal_escape_buffer_ = input.mid(index);
        break;
      }
      index = end + 1;
      continue;
    }
    if (value != 0x00 && value != 0x07) output.append(input[index]);
    ++index;
  }
  return output;
}

void serial::displayTerminalData(const QByteArray &data) {
  const QByteArray filtered = filterTerminalControlSequences(data);
  const QString text = terminal_decoder_
      ? terminal_decoder_->toUnicode(filtered)
      : QString::fromLocal8Bit(filtered);
  if (text.isEmpty()) return;

  QTextCursor cursor(ui->recvBrowser->document());
  cursor.movePosition(QTextCursor::End);
  // 每行第一个可见字符出现时插入时间戳前缀（与普通模式的接收时间戳一致）
  auto ensureLineTimestamp = [&]() {
    if (!terminal_line_start_) return;
    terminal_line_start_ = false;
    if (!show_timestamp_) return;
    QTextCharFormat stampFormat;
    stampFormat.setForeground(QColor("#65d4f4"));
    const QString prefix = QString("[%1] ").arg(QDateTime::currentDateTime().toString(timestamp_format_));
    cursor.insertText(prefix, stampFormat);
    cursor.setCharFormat(QTextCharFormat());
    terminal_prefix_len_ = prefix.length();
  };
  for (int index = 0; index < text.size(); ++index) {
    const QChar character = text[index];
    if (character == '\r') {
      if (index + 1 < text.size() && text[index + 1] == '\n') {
        cursor.movePosition(QTextCursor::EndOfBlock);
        cursor.insertBlock();
        ++index;
        terminal_overwrite_mode_ = false;
        terminal_line_start_ = true;
        terminal_prefix_len_ = 0;
      } else {
        cursor.movePosition(QTextCursor::StartOfBlock);
        cursor.movePosition(QTextCursor::Right, QTextCursor::MoveAnchor, terminal_prefix_len_);
        terminal_overwrite_mode_ = true;
      }
      continue;
    }
    if (character == '\n') {
      cursor.movePosition(QTextCursor::EndOfBlock);
      cursor.insertBlock();
      terminal_overwrite_mode_ = false;
      terminal_line_start_ = true;
      terminal_prefix_len_ = 0;
      continue;
    }
    if (character == '\b' || character.unicode() == 0x7f) {
      if (cursor.positionInBlock() > terminal_prefix_len_) cursor.deletePreviousChar();
      terminal_overwrite_mode_ = false;
      continue;
    }
    if (character == '\t') {
      ensureLineTimestamp();
      cursor.insertText("    ");
      terminal_overwrite_mode_ = false;
      continue;
    }
    if (character.unicode() < 0x20) continue;

    ensureLineTimestamp();
    if (terminal_overwrite_mode_ &&
        cursor.positionInBlock() < cursor.block().length() - 1) {
      cursor.movePosition(QTextCursor::NextCharacter, QTextCursor::KeepAnchor);
    }
    cursor.insertText(character);
  }
  ui->recvBrowser->setTextCursor(cursor);
  ui->recvBrowser->ensureCursorVisible();
}

bool serial::sendTerminalBytes(const QByteArray &data, const QString &localEcho) {
  if (data.isEmpty()) return false;
  if (!is_the_serial_port_open_ || !uart_core_->isOpen()) {
    ui->statusBar->showMessage(QString::fromUtf8("请先打开串口，再使用终端输入"), 2500);
    return false;
  }
  if (is_sending_file_) {
    ui->statusBar->showMessage(QString::fromUtf8("文件发送期间不能使用终端输入"), 2500);
    return false;
  }
  if (!sendPayload(data, false, false, false, false)) return false;

  if (ui->sendStringDisplayCheckBox->isChecked() && !localEcho.isEmpty()) {
    ui->recvBrowser->moveCursor(QTextCursor::End);
    ui->recvBrowser->insertPlainText(localEcho);
    ui->recvBrowser->ensureCursorVisible();
  }
  return true;
}

QByteArray serial::lineEndingBytes() const {
  if (terminal_line_ending_ == "None") return QByteArray();
  if (terminal_line_ending_ == "LF") return QByteArray("\n");
  if (terminal_line_ending_ == "CR") return QByteArray("\r");
  return QByteArray("\r\n");
}

QByteArray serial::applySendScript(const QByteArray &data) const {
  if (data.isEmpty()) return data;
  QByteArray result = data;
  const QString script = ui->sendScriptComboBox->currentText();
  if (script == "ADD8") {
    quint8 sum = 0;
    for (char value : data) sum = static_cast<quint8>(sum + static_cast<quint8>(value));
    result.append(static_cast<char>(sum));
  } else if (script == "XOR8") {
    quint8 value = 0;
    for (char byte : data) value ^= static_cast<quint8>(byte);
    result.append(static_cast<char>(value));
  }
  return result;
}

void serial::sendVisibleTerminalInput() {
  const QString input = ui->terminalSendEdit->text();
  QByteArray data;
  if (ui->hexSendCheckBox->isChecked()) {
    if (!input.trimmed().isEmpty()) {
      data = uart_core_->HexStringToByteArray(input);
      if (data.isEmpty()) {
        ui->terminalSendEdit->setFocus();
        return;
      }
    }
  } else {
    data = input.toLocal8Bit();
  }

  const int outputSize = applySendScript(data).size() + lineEndingBytes().size();
  if (!sendPayload(data, true, true, true, true)) {
    ui->statusBar->showMessage(
        is_the_serial_port_open_ ? QString::fromUtf8("发送失败，请检查输入内容和串口状态")
                                 : QString::fromUtf8("请先打开串口，再发送数据"), 3000);
    ui->terminalSendEdit->setFocus();
    return;
  }

  ui->terminalSendEdit->clear();
  ui->terminalSendEdit->setFocus();
  ui->statusBar->showMessage(
      QString::fromUtf8("发送成功，共 %1 字节").arg(outputSize), 2500);
}

bool serial::sendPayload(const QByteArray &data, bool applyScript, bool appendLineEnding,
                         bool remember, bool echo) {
  if (is_sending_file_) {
    PromptBoxOutputText(QString::fromUtf8("文件发送期间不能插入其他发送数据"));
    return false;
  }
  if (!is_the_serial_port_open_ || !uart_core_->isOpen()) {
    PromptBoxOutputText(QString::fromUtf8("串口未打开，无法发送"));
    return false;
  }

  QByteArray output = applyScript ? applySendScript(data) : data;
  if (appendLineEnding) output.append(lineEndingBytes());
  if (output.isEmpty()) {
    PromptBoxOutputText(QString::fromUtf8("发送内容不能为空"));
    return false;
  }

  const qint64 queued = uart_core_->write(output);
  if (queued < 0) {
    PromptBoxOutputText(QString::fromUtf8("发送失败: 串口不可写"));
    return false;
  }

  tx_quantity_ += output.size();
  if (remember) last_sent_data_ = output;
  updateCounterDisplay();
  if (echo && ui->sendStringDisplayCheckBox->isChecked()) echoSentData(output);
  return true;
}

void serial::echoSentData(const QByteArray &data, const QString &prefix) {
  static const char *colors[] = {"#ffb11b", "#65d4f4", "#f38ba8"};
  const int colorIndex = qBound(0, ui->sendColorComboBox->currentIndex(), 2);
  QString display;
  if (ui->hexSendCheckBox->isChecked()) {
    display = QString::fromLatin1(data.toHex(' ')).toUpper();
  } else {
    display = QString::fromLocal8Bit(data).toHtmlEscaped();
  }
  display.replace("\r", "\\r").replace("\n", "\\n");
  ui->recvBrowser->append(QString("<span style=\"color:%1;\">[%2] %3</span>")
                          .arg(colors[colorIndex], prefix, display));
}

void serial::updateCounterDisplay() {
  tx_display_->setText(QString::fromUtf8("发送: ") + QString::number(tx_quantity_));
  rx_display_->setText(QString::fromUtf8("接收: %1 - %2")
                       .arg(rx_quantity_).arg(rx_frame_count_));
}

void serial::finishFileSend(const QString &status, bool completed) {
  file_send_timer_->stop();
  is_sending_file_ = false;
  if (send_file_) {
    send_file_->close();
    delete send_file_;
    send_file_ = nullptr;
  }

  ui->sendFileButton->setText(QString::fromUtf8("□  发送文件"));
  ui->checkBox_3->setEnabled(true);
  custom_send_panel_->setEnabled(true);
  ui->sendButton->setEnabled(true);
  if (completed) {
    ui->fileSendProgressBar->setValue(100);
    ui->fileSendProgressBar->setVisible(true);
  } else {
    ui->fileSendProgressBar->setVisible(false);
  }
  if (!status.isEmpty()) ui->fileInfoLabel->setText(status);
}

serial::~serial(){
  settings_.setValue("window/geometry", saveGeometry());
  settings_.sync();
  delete terminal_decoder_;
  terminal_decoder_ = nullptr;
  if (send_file_) {
    send_file_->close();
    delete send_file_;
    send_file_ = nullptr;
  }
  uart_core_->UnInit();
  delete uart_core_;
  delete ui;
}

void serial::fitWindowToAvailableScreen(QScreen *targetScreen) {
  if (!targetScreen) {
    targetScreen = QGuiApplication::screenAt(frameGeometry().center());
    if (!targetScreen) targetScreen = QGuiApplication::primaryScreen();
  }
  if (!targetScreen) return;

  const QRect available = targetScreen->availableGeometry();
  setMinimumSize(qMin(720, qMax(360, available.width() - 32)),
                 qMin(420, qMax(320, available.height() - 32)));

  const int targetWidth = qMin(width(), qMax(minimumWidth(), available.width() - 16));
  const int targetHeight = qMin(height(), qMax(minimumHeight(), available.height() - 16));
  if (targetWidth != width() || targetHeight != height()) resize(targetWidth, targetHeight);

  const QRect frame = frameGeometry();
  const int frameX = qBound(available.left(), frame.left(),
                            qMax(available.left(), available.right() - frame.width() + 1));
  const int frameY = qBound(available.top(), frame.top(),
                            qMax(available.top(), available.bottom() - frame.height() + 1));
  move(frameX, frameY);
}

void serial::StatusBarInitialization(){
  QStatusBar* bar = ui->statusBar;
  bar->setSizeGripEnabled(false);

  connect_display_ = new QLabel(bar);
  serial_info_display_ = new QLabel(bar);
  connect_display_->hide();
  serial_info_display_->hide();

  tx_display_ = new QLabel(QString::fromUtf8("发送: 0"), bar);
  tx_display_->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
  rx_display_ = new QLabel(QString::fromUtf8("接收: 0 - 0"), bar);
  rx_display_->setAlignment(Qt::AlignCenter);

  QPushButton *resetCounterButton = new QPushButton(QString::fromUtf8("复位计数"), bar);
  resetCounterButton->setCursor(Qt::PointingHandCursor);
  connect(resetCounterButton, &QPushButton::clicked, this, [this]() {
    rx_quantity_ = 0;
    tx_quantity_ = 0;
    rx_frame_count_ = 0;
    tx_display_->setText(QString::fromUtf8("发送: 0"));
    rx_display_->setText(QString::fromUtf8("接收: 0 - 0"));
  });

  bar->addWidget(tx_display_, 1);
  bar->addWidget(rx_display_, 1);
  bar->addPermanentWidget(resetCounterButton);
}

void serial::setSerialUiOpen(bool open) {
  is_the_serial_port_open_ = open;
  missing_port_polls_ = 0;
  ui->portComboBox->setEnabled(!open);
  ui->baudComboBox->setEnabled(!open);
  ui->dataBitsComboBox->setEnabled(!open);
  ui->parityComboBox->setEnabled(!open);
  ui->stopBitsComboBox->setEnabled(!open);
  ui->refreshButton->setEnabled(!open);
  ui->refreshPortButton->setEnabled(!open);
  ui->dtrButton->setEnabled(open);
  ui->rtsButton->setEnabled(open);
  ui->openPortButton->setText(open ? QString::fromUtf8("关闭") : QString::fromUtf8("打开"));
  custom_send_panel_->setSerialPortOpen(open);

  if (!open) {
    dtr_state_ = false;
    rts_state_ = false;
    QSignalBlocker dtrBlocker(ui->dtrButton);
    QSignalBlocker rtsBlocker(ui->rtsButton);
    ui->riButton->setChecked(false);
    ui->dsrButton->setChecked(false);
    ui->ctsButton->setChecked(false);
    ui->dtrButton->setChecked(false);
    ui->rtsButton->setChecked(false);
    serial_info_display_->clear();
    ui->openPortButton->setToolTip(QString());
  }
  updateReceiveLogUi();
}

void serial::updateLineSignals() {
  if (!is_the_serial_port_open_) return;
  const QSerialPort::PinoutSignals pinSignals = uart_core_->pinoutSignals();
  ui->riButton->setChecked(pinSignals.testFlag(QSerialPort::RingIndicatorSignal));
  ui->dsrButton->setChecked(pinSignals.testFlag(QSerialPort::DataSetReadySignal));
  ui->ctsButton->setChecked(pinSignals.testFlag(QSerialPort::ClearToSendSignal));

  QSignalBlocker dtrBlocker(ui->dtrButton);
  QSignalBlocker rtsBlocker(ui->rtsButton);
  ui->dtrButton->setChecked(dtr_state_);
  ui->rtsButton->setChecked(rts_state_);
}

void serial::handleSerialError(int error, const QString &message) {
  if (!is_the_serial_port_open_ || manual_closing_) return;
  if (error != QSerialPort::ResourceError &&
      error != QSerialPort::DeviceNotFoundError &&
      error != QSerialPort::PermissionError) return;

  manual_closing_ = true;
  uart_core_->close();
  manual_closing_ = false;
  setSerialUiOpen(false);
  if (auto_send_timer_->isActive()) ui->checkBox_3->setChecked(false);
  if (is_sending_file_) finishFileSend(QString::fromUtf8("串口异常断开，文件发送中断"));
  terminal_input_text_.clear();
  PromptBoxOutputText(QString::fromUtf8("串口异常断开: ") + message);

  auto_open_pending_ = false;
  if (ui->autoReconnectCheckBox->isChecked()) {
    reconnect_pending_ = true;
    reconnect_timer_->start();
    PromptBoxOutputText(QString::fromUtf8("已启动自动重连"));
  } else {
    reconnect_pending_ = false;
    reconnect_timer_->stop();
  }
}

QString serial::selectedPortName() {
  const QString data = ui->portComboBox->currentData().toString();
  if (!data.isEmpty()) return data;

  const std::string legacyName = ExtractParentheses(ui->portComboBox->currentText().toStdString());
  return legacyName == "NULL" ? ui->portComboBox->currentText()
                              : QString::fromStdString(legacyName);
}

void serial::refreshPortList(const QString &preferredPortName) {
  const QString wantedPort = preferredPortName.isEmpty() ? selectedPortName()
                                                          : preferredPortName;
  QSignalBlocker blocker(ui->portComboBox);
  ui->portComboBox->clear();

  for (const QSerialPortInfo &info : QSerialPortInfo::availablePorts()) {
    const QString portName = info.portName().trimmed();
    if (portName.isEmpty()) continue;
#ifdef Q_OS_MACOS
    if (portName.startsWith("tty.", Qt::CaseInsensitive)) continue;
#endif
    if (ui->portComboBox->findData(portName) >= 0) continue;

    // 显示端口名（COMx / cu.*），与设备管理器的“端口名”一致；
    // 设备描述和路径放到提示中，便于识别具体硬件。
    ui->portComboBox->addItem(portName, portName);
    const int index = ui->portComboBox->count() - 1;
    QStringList tipLines;
    const QString description = info.description().trimmed();
    if (!description.isEmpty() &&
        description.compare(portName, Qt::CaseInsensitive) != 0) {
      tipLines << QString::fromUtf8("设备描述：%1").arg(description);
    }
    const QString location = info.systemLocation().trimmed();
    if (!location.isEmpty() && !tipLines.contains(location)) {
      tipLines << QString::fromUtf8("设备路径：%1").arg(location);
    }
    if (!tipLines.isEmpty()) {
      ui->portComboBox->setItemData(index, tipLines.join("\n"), Qt::ToolTipRole);
    }
  }

  const int preferredIndex = ui->portComboBox->findData(wantedPort);
  if (preferredIndex >= 0) ui->portComboBox->setCurrentIndex(preferredIndex);
}

void serial::attemptAutomaticOpen() {
  if (is_the_serial_port_open_) {
    reconnect_pending_ = false;
    auto_open_pending_ = false;
    reconnect_timer_->stop();
    return;
  }
  if (!auto_open_pending_ &&
      !(reconnect_pending_ && ui->autoReconnectCheckBox->isChecked())) return;

  refreshPortList(last_port_name_);
  const int targetIndex = ui->portComboBox->findData(last_port_name_);
  if (targetIndex < 0) {
    if (!reconnect_timer_->isActive()) reconnect_timer_->start();
    return;
  }
  ui->portComboBox->setCurrentIndex(targetIndex);
  automatic_open_attempt_ = true;
  on_openPortButton_clicked();
  automatic_open_attempt_ = false;
  if (is_the_serial_port_open_) {
    reconnect_pending_ = false;
    auto_open_pending_ = false;
    reconnect_timer_->stop();
    PromptBoxOutputText(QString::fromUtf8("自动连接成功"));
  } else if (!reconnect_timer_->isActive()) {
    reconnect_timer_->start();
  }
}

void serial::saveFavoriteSettings() {
  settings_.setValue("favorite/port", ui->portComboBox->currentText());
  settings_.setValue("favorite/portName", selectedPortName());
  settings_.setValue("favorite/baud", ui->baudComboBox->currentText());
  settings_.setValue("favorite/dataBits", ui->dataBitsComboBox->currentText());
  settings_.setValue("favorite/parity", ui->parityComboBox->currentText());
  settings_.setValue("favorite/stopBits", ui->stopBitsComboBox->currentText());
  settings_.setValue("favorite/hexReceive", ui->hexRecvCheckBox->isChecked());
  settings_.setValue("favorite/hexSend", ui->hexSendCheckBox->isChecked());
  settings_.setValue("favorite/breakFrame", ui->breakFrameCheckBox->isChecked());
  settings_.setValue("favorite/breakMs", ui->breakFrameLineEdit->text());
  settings_.setValue("favorite/receiveScript", ui->receiveScriptComboBox->currentText());
  settings_.setValue("favorite/sendScript", ui->sendScriptComboBox->currentText());
  settings_.setValue("favorite/saveReceive", ui->saveReceiveCheckBox->isChecked());
  settings_.setValue("favorite/showSent", ui->sendStringDisplayCheckBox->isChecked());
  settings_.setValue("favorite/terminalMode", ui->checkBox_5->isChecked());
  settings_.setValue("favorite/autoOpen", ui->autoOpenCheckBox->isChecked());
  settings_.setValue("favorite/autoReconnect", ui->autoReconnectCheckBox->isChecked());
  settings_.setValue("favorite/exists", true);
  settings_.sync();
  ui->favoriteButton->setText(QString::fromUtf8("★"));
  ui->favoriteButton->setToolTip(QString::fromUtf8("当前配置已保存，启动时自动恢复"));
  ui->statusBar->showMessage(QString::fromUtf8("当前串口配置已收藏"), 2500);
}

void serial::restoreFavoriteSettings() {
  timestamp_format_ = settings_.value("timestampFormat", timestamp_format_).toString();
  terminal_line_ending_ = settings_.value("lineEnding", terminal_line_ending_).toString();
  if (!settings_.value("favorite/exists", false).toBool()) return;

  auto restoreCombo = [this](QComboBox *combo, const QString &key) {
    const QString value = settings_.value(key).toString();
    if (!value.isEmpty()) combo->setCurrentText(value);
  };
  last_port_display_ = settings_.value("favorite/port").toString();
  last_port_name_ = settings_.value("favorite/portName").toString();
  if (last_port_name_.isEmpty()) {
    const std::string restoredName = ExtractParentheses(last_port_display_.toStdString());
    if (restoredName != "NULL") last_port_name_ = QString::fromStdString(restoredName);
  }
  refreshPortList(last_port_name_);
  restoreCombo(ui->baudComboBox, "favorite/baud");
  restoreCombo(ui->dataBitsComboBox, "favorite/dataBits");
  restoreCombo(ui->parityComboBox, "favorite/parity");
  restoreCombo(ui->stopBitsComboBox, "favorite/stopBits");
  restoreCombo(ui->receiveScriptComboBox, "favorite/receiveScript");
  restoreCombo(ui->sendScriptComboBox, "favorite/sendScript");

  ui->hexRecvCheckBox->setChecked(settings_.value("favorite/hexReceive", false).toBool());
  ui->hexSendCheckBox->setChecked(settings_.value("favorite/hexSend", false).toBool());
  ui->breakFrameCheckBox->setChecked(settings_.value("favorite/breakFrame", false).toBool());
  ui->breakFrameLineEdit->setText(settings_.value("favorite/breakMs", "20").toString());
  ui->saveReceiveCheckBox->setChecked(settings_.value("favorite/saveReceive", false).toBool());
  ui->sendStringDisplayCheckBox->setChecked(settings_.value("favorite/showSent", false).toBool());
  ui->checkBox_5->setChecked(settings_.value("favorite/terminalMode", true).toBool());
  ui->autoOpenCheckBox->setChecked(settings_.value("favorite/autoOpen", false).toBool());
  ui->autoReconnectCheckBox->setChecked(settings_.value("favorite/autoReconnect", true).toBool());
  ui->favoriteButton->setText(QString::fromUtf8("★"));
  ui->favoriteButton->setToolTip(QString::fromUtf8("已恢复收藏配置；再次点击可覆盖保存"));
  ui->terminalEditButton->setToolTip(QString::fromUtf8("当前行结束符: ") + terminal_line_ending_);
}

void serial::on_refreshButton_clicked() {
  const QString previousPort = selectedPortName();
  refreshPortList(previousPort);
  last_port_display_ = ui->portComboBox->currentText();
  last_port_name_ = selectedPortName();
  ui->statusBar->showMessage(
      QString::fromUtf8("已发现 %1 个串口").arg(ui->portComboBox->count()), 2000);
}

std::string serial::ExtractParentheses(const std::string& str) {
    std::size_t start_pos = str.rfind('(');
    std::size_t end_pos = str.rfind(')');

    if (start_pos == std::string::npos || end_pos == std::string::npos || start_pos >= end_pos) {
        return "NULL";
    }

    return str.substr(start_pos + 1, end_pos - start_pos - 1);
}

void serial::on_openPortButton_clicked() {
  if (ui->portComboBox->currentText().isEmpty()) {
    PromptBoxOutputText(QString::fromUtf8("没有可用的串口"));
    return;
  }

  const QString portText = ui->portComboBox->currentText();
  const QString uartName = selectedPortName();

  if (!is_the_serial_port_open_) {
    static const int parityValues[] = {0, 2, 3, 4, 5};
    uart_core_->data_bits_ = ui->dataBitsComboBox->currentText().toInt();
    uart_core_->parity_bits_ = parityValues[ui->parityComboBox->currentIndex()];
    uart_core_->stop_bits_ = ui->stopBitsComboBox->currentText() == "1.5"
        ? 3 : ui->stopBitsComboBox->currentText().toInt();
    uart_core_->baud_rate_ = ui->baudComboBox->currentText().toInt();
    uart_core_->serial_name_ = uartName;

    if (!uart_core_->open(uart_core_->serial_name_, uart_core_->baud_rate_,
                          uart_core_->data_bits_, uart_core_->parity_bits_,
                          uart_core_->stop_bits_, uart_core_->flow_control_)) {
      if (!automatic_open_attempt_) {
        PromptBoxOutputText(QString::fromUtf8("打开串口失败: ") + uart_core_->serial_name_ +
                            QString::fromUtf8(" — ") + uart_core_->errorString());
      } else {
        ui->statusBar->showMessage(QString::fromUtf8("自动连接等待端口可用…"), 1400);
      }
      return;
    }

    last_port_name_ = uart_core_->serial_name_;
    last_port_display_ = portText;
    setSerialUiOpen(true);
    reconnect_pending_ = false;
    auto_open_pending_ = false;
    reconnect_timer_->stop();

    const QString serialInfo = QString("%1 | %2bps | %3-%4-%5")
        .arg(uart_core_->serial_name_)
        .arg(uart_core_->baud_rate_)
        .arg(uart_core_->data_bits_)
        .arg(ui->parityComboBox->currentText())
        .arg(ui->stopBitsComboBox->currentText());
    serial_info_display_->setText(serialInfo);
    ui->openPortButton->setToolTip(serialInfo);
    PromptBoxOutputText(QString::fromUtf8("串口已打开: ") + serialInfo);

    if (ui->saveReceiveCheckBox->isChecked()) {
      PromptBoxOutputText(QString::fromUtf8("接收数据保存到: ") + uart_core_->receiveLogFilePath());
    }
    waveform_panel_->setSerialFormat(uart_core_->data_bits_, uart_core_->parity_bits_,
                                     uart_core_->stop_bits_);
    updateLineSignals();
    return;
  }

  manual_closing_ = true;
  uart_core_->close();
  manual_closing_ = false;
  reconnect_pending_ = false;
  auto_open_pending_ = false;
  reconnect_timer_->stop();
  ui->autoOpenCheckBox->setChecked(false);
  setSerialUiOpen(false);
  terminal_input_text_.clear();
  PromptBoxOutputText(QString::fromUtf8("串口已关闭"));

  if (auto_send_timer_->isActive()) {
    ui->checkBox_3->setChecked(false);
  }
  if (is_sending_file_) finishFileSend(QString::fromUtf8("串口已关闭，文件发送中断"));
}

void serial::on_sendButton_clicked(){
  QMessageBox::information(this, QString::fromUtf8("发送脚本"), QString::fromUtf8(
    "None：原样发送。\n"
    "ADD8：在行结束符之前追加数据字节累加和的低 8 位。\n"
    "XOR8：在行结束符之前追加数据字节的异或校验值。\n\n"
    "普通模式下脚本应用于发送框内容；终端模式为实时按键传输，不追加脚本校验。"));
}

void serial::PromptBoxOutputText(const QString &text){
  if (ui->checkBox_5->isChecked()) {
    ui->statusBar->showMessage(text, 4000);
    return;
  }
  ui->recvBrowser->moveCursor(QTextCursor::End);
  ui->recvBrowser->insertPlainText(text + "\n");
  ui->recvBrowser->ensureCursorVisible();
}

void serial::UartShowWithTimestamp(QByteArray &display_read_data) {
  // 获取当前时间戳，使用不同颜色显示
  QDateTime currentDateTime = QDateTime::currentDateTime();
  QString timestamp = currentDateTime.toString(timestamp_format_);
  QString coloredTimestamp = QString("<span style=\"color:#65d4f4;\">[%1]</span> ")
      .arg(timestamp.toHtmlEscaped());

  if (ui->hexRecvCheckBox->checkState()) {
    // HEX 模式：整块数据转 HEX 字符串，一行显示
    QString hexData;
    for (int i = 0; i < display_read_data.size(); ++i) {
      hexData += QString::number(static_cast<unsigned char>(display_read_data[i]), 16).rightJustified(2, '0') + " ";
    }
    if (!hexData.isEmpty()) {
      ui->recvBrowser->append(coloredTimestamp + hexData.trimmed());
    }
  } else {
    // 文本模式：去除尾部多余换行，然后按行显示
    QString text = QString::fromLocal8Bit(display_read_data);
    // 去除尾部的换行符
    while (text.endsWith('\n') || text.endsWith('\r')) {
      text.chop(1);
    }
    if (text.isEmpty()) return;

    QStringList lines = text.split(QRegularExpression("\\r\\n|\\n|\\r"));
    for (const QString &line : lines) {
      ui->recvBrowser->append(coloredTimestamp + line.toHtmlEscaped());
    }
  }
}

// 读取从自定义串口类获得的数据（缓冲模式）
void serial::ReadUartData() {
  QByteArray read_data = uart_core_->UartBufferRead();
  if (read_data.isEmpty()) return;

  const bool startsNewFrame = recv_buffer_.isEmpty();
  recv_buffer_.append(read_data);
  if (startsNewFrame) receive_frame_timer_.restart();

  received_history_.append(read_data);
  static const int MAX_RECEIVE_HISTORY = 16 * 1024 * 1024;
  static const int RETAINED_RECEIVE_HISTORY = 12 * 1024 * 1024;
  if (received_history_.size() > MAX_RECEIVE_HISTORY) {
    received_history_.remove(0, received_history_.size() - RETAINED_RECEIVE_HISTORY);
  }
  rx_quantity_ += read_data.length();
  updateCounterDisplay();

  // 持续数据流下断帧定时器会被不断重启，必须限制最长显示延迟，
  // 同时避免待显示数据无限增长。
  static const int MAX_PENDING_DISPLAY_BYTES = 4 * 1024 * 1024;
  static const int MAX_DISPLAY_LATENCY_MS = 100;
  const bool pendingTooLarge = recv_buffer_.size() >= MAX_PENDING_DISPLAY_BYTES;
  const bool latencyExceeded = display_flush_timer_.isValid() &&
      display_flush_timer_.elapsed() >= MAX_DISPLAY_LATENCY_MS;
  if (pendingTooLarge || latencyExceeded) {
    display_timer_->stop();
    DisplayBufferedData();
    if (pendingTooLarge) {
      ui->statusBar->showMessage(
          QString::fromUtf8("待显示数据过多，已立即刷新显示"), 2000);
    }
    return;
  }

  if (ui->checkBox_5->isChecked()) {
    if (!display_timer_->isActive()) display_timer_->start(10);
  } else if (ui->breakFrameCheckBox->isChecked()) {
    static const int MAX_FRAME_BYTES = 1024 * 1024;
    static const int MAX_FRAME_DURATION_MS = 5000;
    if (recv_buffer_.size() >= MAX_FRAME_BYTES ||
        (receive_frame_timer_.isValid() &&
         receive_frame_timer_.elapsed() >= MAX_FRAME_DURATION_MS)) {
      display_timer_->stop();
      DisplayBufferedData();
      ui->statusBar->showMessage(QString::fromUtf8("连续接收已达到单帧安全上限，数据已强制断帧"), 2000);
      return;
    }

    bool ok = false;
    const int interval = ui->breakFrameLineEdit->text().toInt(&ok);
    display_timer_->start(ok && interval > 0 ? interval : 20);
  } else if (!display_timer_->isActive()) {
    display_timer_->start(50);
  }
}

void serial::onDisplayTimerTimeout() {
  DisplayBufferedData();
}

void serial::DisplayBufferedData() {
  if (recv_buffer_.isEmpty()) return;

  QByteArray display_data = recv_buffer_;
  recv_buffer_.clear();
  receive_frame_timer_.invalidate();
  display_flush_timer_.restart();
  if (display_data.isEmpty()) return;

  ++rx_frame_count_;
  updateCounterDisplay();

  if (waveform_dock_->isVisible()) {
    waveform_panel_->feedRawData(display_data);
  }

  if (ui->checkBox_5->isChecked()) {
    displayTerminalData(display_data);
    uart_core_->UartReadBufferClean();
    return;
  }

  if (!show_timestamp_) {
    if (ui->hexRecvCheckBox->isChecked()) {
      QString hexData;
      for (int i = 0; i < display_data.size(); ++i) {
        hexData += QString::number(static_cast<unsigned char>(display_data[i]), 16).rightJustified(2, '0') + " ";
      }
      ui->recvBrowser->append(hexData.trimmed());
    } else {
      QString text = QString::fromLocal8Bit(display_data);
      while (text.endsWith('\n') || text.endsWith('\r')) {
        text.chop(1);
      }
      const QStringList lines = text.split(QRegularExpression("\\r\\n|\\n|\\r"));
      ui->recvBrowser->moveCursor(QTextCursor::End);
      for (const QString &line : lines) {
        ui->recvBrowser->insertPlainText(line + "\n");
      }
      ui->recvBrowser->ensureCursorVisible();
    }
  } else {
    UartShowWithTimestamp(display_data);
  }

  uart_core_->UartReadBufferClean();
}

void serial::on_checkBox_3_stateChanged(int state) {
  if (state == Qt::Checked) {
    if (is_sending_file_) {
      QMessageBox::information(this, QString::fromUtf8("定时发送"),
                               QString::fromUtf8("文件发送期间不能启动定时发送。"));
      ui->checkBox_3->setChecked(false);
      return;
    }
    if (!is_the_serial_port_open_) {
      QMessageBox::warning(this, QString::fromUtf8("提示"),
                           QString::fromUtf8("串口未打开，无法启动定时发送"));
      ui->checkBox_3->setChecked(false);
      return;
    }
    if (last_sent_data_.isEmpty()) {
      QMessageBox::information(this, QString::fromUtf8("定时发送"),
                               QString::fromUtf8("请先通过终端或扩展命令成功发送一帧数据。"));
      ui->checkBox_3->setChecked(false);
      return;
    }

    bool ok = false;
    const double seconds = ui->lineEdit->text().toDouble(&ok);
    const int interval = qRound(seconds * 1000.0);
    if (!ok || interval <= 0) {
      QMessageBox::warning(this, QString::fromUtf8("提示"),
                           QString::fromUtf8("请输入有效的定时间隔（秒）"));
      ui->checkBox_3->setChecked(false);
      return;
    }
    auto_send_timer_->start(interval);
    ui->lineEdit->setEnabled(false);
  } else {
    auto_send_timer_->stop();
    ui->lineEdit->setEnabled(true);
  }
}

void serial::onAutoSendTimerTimeout() {
  if (!is_the_serial_port_open_) {
    ui->checkBox_3->setChecked(false);
    return;
  }
  if (last_sent_data_.isEmpty()) {
    ui->checkBox_3->setChecked(false);
    QMessageBox::information(this, QString::fromUtf8("定时发送"),
                             QString::fromUtf8("请先通过终端或扩展命令成功发送一帧数据。"));
    return;
  }
  sendPayload(last_sent_data_, false, false, false, true);
}

void serial::on_clearTextButton_clicked(){
  recv_buffer_.clear();
  receive_frame_timer_.invalidate();
  display_flush_timer_.invalidate();
  display_timer_->stop();
  received_history_.clear();
  terminal_input_text_.clear();
  terminal_escape_buffer_.clear();
  delete terminal_decoder_;
  terminal_decoder_ = QTextCodec::codecForLocale()->makeDecoder();
  terminal_overwrite_mode_ = false;
  terminal_line_start_ = true;
  terminal_prefix_len_ = 0;
  ui->recvBrowser->clear();
  ui->recvBrowser->moveCursor(QTextCursor::End);
  ui->statusBar->showMessage(QString::fromUtf8("终端与接收缓存已清空"), 2000);
}

void serial::on_saveDataButton_clicked(){
  if (received_history_.isEmpty()) {
    QMessageBox::information(this, QString::fromUtf8("保存接收数据"),
                             QString::fromUtf8("当前没有可保存的接收数据。"));
    return;
  }
  const QString filePath = QFileDialog::getSaveFileName(
      this, QString::fromUtf8("保存原始接收数据"), "serial_receive.bin",
      QString::fromUtf8("二进制文件 (*.bin);;所有文件 (*.*)"));
  if (filePath.isEmpty()) return;

  QFile file(filePath);
  if (!file.open(QIODevice::WriteOnly)) {
    QMessageBox::warning(this, QString::fromUtf8("错误"),
                         QString::fromUtf8("无法保存文件: ") + filePath);
    return;
  }
  if (file.write(received_history_) != received_history_.size()) {
    QMessageBox::warning(this, QString::fromUtf8("错误"),
                         QString::fromUtf8("接收数据未能完整写入文件。"));
    return;
  }
  ui->statusBar->showMessage(QString::fromUtf8("接收数据已保存到: ") + filePath, 3000);
}

void serial::on_actionExit_triggered(){
  QApplication* app = qApp;
  app->exit(0);
}

void serial::on_actionPreferences_triggered(){
  bool ok;
  QFont font = QFontDialog::getFont(&ok, ui->recvBrowser->font(), this);
  if (ok) {
    ui->recvBrowser->setFont(font);
    ui->terminalSendEdit->setFont(font);
    settings_.setValue("terminalFont", font.toString());
    ui->statusBar->showMessage(QString::fromUtf8("终端字体已更新"), 2000);
  }
}

void serial::on_actionShowTimestamp_triggered(){
  ui->receiveScriptComboBox->setCurrentText(
      show_timestamp_ ? QString("None") : QString("Add Timestamp"));
  updateTimestampMode();
}

void serial::on_actionAboutInfo_triggered(){
  QMessageBox about(this);
  about.setWindowTitle(QString::fromUtf8("关于"));
  about.setIconPixmap(windowIcon().pixmap(64, 64));
  about.setText(QString::fromUtf8(
    "<div style='min-width: 320px;'>"
    "<p style='margin: 0 0 10px 0; font-size: 16pt; font-weight: bold; color: #1f4e79;'>串口调试助手</p>"
    "<p style='margin: 4px 0; color: #334155;'>版本：%1</p>"
    "<p style='margin: 4px 0; color: #334155;'>作者：QtSerial</p>"
    "<p style='margin: 4px 0; color: #64748b;'>基于 Qt 开发的串口调试工具</p>"
    "</div>"
  ).arg(APP_VERSION));
  about.setStandardButtons(QMessageBox::Ok);
  about.button(QMessageBox::Ok)->setText(QString::fromUtf8("确定"));
  about.setStyleSheet(QString::fromUtf8(R"QSS(
    QMessageBox { background: #f8fafc; }
    QMessageBox QLabel { color: #334155; background: transparent; }
    QMessageBox QPushButton {
      min-width: 84px;
      padding: 6px 18px;
      color: white;
      background: #2563eb;
      border: 1px solid #1d4ed8;
      border-radius: 4px;
      font-weight: bold;
    }
    QMessageBox QPushButton:hover { background: #3b82f6; }
    QMessageBox QPushButton:pressed { background: #1d4ed8; }
  )QSS"));
  about.exec();
}

void serial::on_actionCustomSend_triggered(){
  const bool show = !custom_send_dock_->isVisible();
  custom_send_dock_->setVisible(show);
  if (show) custom_send_dock_->raise();
  ui->statusBar->showMessage(
      show ? QString::fromUtf8("已打开扩展命令面板")
           : QString::fromUtf8("已收起扩展命令面板"), 2000);
}

void serial::on_actionWaveform_triggered(){
  const bool show = !waveform_dock_->isVisible();
  waveform_dock_->setVisible(show);
  if (show) waveform_dock_->raise();
  ui->statusBar->showMessage(
      show ? QString::fromUtf8("已打开波形面板")
           : QString::fromUtf8("已收起波形面板"), 2000);
}

void serial::on_customSendButton_clicked(){
  on_actionCustomSend_triggered();
}

void serial::onCustomSendData(const QByteArray &data){
  sendPayload(data, true, false, true, true);
}

void serial::on_sendFileButton_clicked() {
  if (is_sending_file_) {
    finishFileSend(QString::fromUtf8("文件发送已取消"));
    return;
  }

  // 选择文件
  QString filePath = QFileDialog::getOpenFileName(this,
    QString::fromUtf8("选择要发送的文件"), "",
    QString::fromUtf8("所有文件 (*.*)"));
  if (filePath.isEmpty()) return;

  if (!is_the_serial_port_open_) {
    QMessageBox::warning(this, QString::fromUtf8("提示"),
      QString::fromUtf8("串口未打开，无法发送文件"));
    return;
  }

  send_file_ = new QFile(filePath, this);
  if (!send_file_->open(QIODevice::ReadOnly)) {
    QMessageBox::warning(this, QString::fromUtf8("错误"),
      QString::fromUtf8("无法打开文件: ") + filePath);
    delete send_file_;
    send_file_ = nullptr;
    return;
  }

  file_total_size_ = send_file_->size();
  file_sent_size_ = 0;

  // 显示文件信息
  QString fileName = QFileInfo(filePath).fileName();
  QString sizeStr;
  if (file_total_size_ < 1024) {
    sizeStr = QString::number(file_total_size_) + " B";
  } else if (file_total_size_ < 1024 * 1024) {
    sizeStr = QString::number(file_total_size_ / 1024.0, 'f', 2) + " KB";
  } else {
    sizeStr = QString::number(file_total_size_ / (1024.0 * 1024.0), 'f', 2) + " MB";
  }
  ui->fileInfoLabel->setText(QString::fromUtf8("文件: %1 (%2)").arg(fileName).arg(sizeStr));

  if (auto_send_timer_->isActive()) ui->checkBox_3->setChecked(false);
  custom_send_panel_->stopLoop();

  // 显示进度条并开始发送
  ui->fileSendProgressBar->setVisible(true);
  ui->fileSendProgressBar->setValue(0);
  ui->sendFileButton->setText(QString::fromUtf8("■  取消发送"));
  ui->checkBox_3->setEnabled(false);
  custom_send_panel_->setEnabled(false);
  is_sending_file_ = true;

  // 按当前波特率估算一包在线路上的发送时间，避免无限堆积到 Qt 写缓冲。
  const int baud = qMax(1, uart_core_->baud_rate_);
  const int packetInterval = qMax(5, (512 * 10 * 1000 + baud - 1) / baud);
  file_send_timer_->start(packetInterval);
}

void serial::onFileSendTimerTimeout() {
  if (!is_sending_file_) {
    file_send_timer_->stop();
    return;
  }
  if (!send_file_) {
    finishFileSend(QString::fromUtf8("文件发送失败：文件句柄无效"));
    return;
  }
  if (!is_the_serial_port_open_ || !uart_core_->isOpen()) {
    finishFileSend(QString::fromUtf8("串口已关闭，文件发送中断"));
    return;
  }

  static const int CHUNK_SIZE = 512;
  QByteArray chunk = send_file_->read(CHUNK_SIZE);
  if (chunk.isEmpty()) {
    if (send_file_->error() != QFile::NoError) {
      finishFileSend(QString::fromUtf8("文件读取失败，发送中断"));
    } else {
      finishFileSend(ui->fileInfoLabel->text() + QString::fromUtf8(" - 发送完成"), true);
    }
    return;
  }

  const qint64 queued = uart_core_->write(chunk);
  if (queued <= 0) {
    finishFileSend(QString::fromUtf8("文件发送失败：串口不可写"));
    return;
  }
  if (queued < chunk.size()) {
    if (!send_file_->seek(send_file_->pos() - (chunk.size() - queued))) {
      finishFileSend(QString::fromUtf8("文件发送失败：无法恢复未发送数据"));
      return;
    }
    chunk.truncate(static_cast<int>(queued));
  }

  tx_quantity_ += queued;
  updateCounterDisplay();
  if (ui->sendStringDisplayCheckBox->isChecked()) {
    echoSentData(chunk, QString::fromUtf8("TX 文件"));
  }

  file_sent_size_ += queued;
  const int progress = file_total_size_ > 0
      ? static_cast<int>((file_sent_size_ * 100) / file_total_size_) : 100;
  ui->fileSendProgressBar->setValue(qBound(0, progress, 100));
}

void serial::on_portComboBox_activated(const QString &arg1){
  last_port_display_ = arg1;
  last_port_name_ = selectedPortName();
}
}
