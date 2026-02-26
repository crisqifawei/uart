#include <QFontDialog>
#include <QDateTime>
#include <QTextStream>
#include <QMessageBox>
#include <QFileInfo>
#include "uart_interaction.h"
#include "uart_setting.h"
#include "ui_uart_interface.h"

#ifdef Q_OS_WIN
#include <windows.h>
#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")
#endif


namespace UartNamespace {
serial::serial(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::serial){
  ui->setupUi(this);
  ui->retranslateUi(this);

  // 设置窗口标题：工具名 + 版本号
  setWindowTitle(QString::fromUtf8("串口调试助手 ") + APP_VERSION);

  // 优化窗口边距，使上下左右边框显示最小
  centralWidget()->layout()->setContentsMargins(2, 2, 2, 2);
  centralWidget()->layout()->setSpacing(2);

  // 设置整体样式：背景层次感 + 按钮深色
  setStyleSheet(
    // 主窗口浅灰底
    "QMainWindow { background-color: #f5f5f5; }"
    // 接收区域：白色背景
    "QGroupBox#groupBox_4 { background-color: #ffffff; border: 1px solid #d0d0d0; border-radius: 3px; }"
    // 串口设置区域：稍深
    "QGroupBox#groupBox { background-color: #e8ecf0; border: 1px solid #c0c0c0; border-radius: 3px; padding: 4px; }"
    // 按钮操作区域：更深
    "QGroupBox#groupBox_2 { background-color: #dce0e5; border: 1px solid #b0b8c0; border-radius: 3px; padding: 4px; }"
    // 发送区域：中间色
    "QGroupBox#groupBox_3 { background-color: #e2e6ea; border: 1px solid #c0c8d0; border-radius: 3px; padding: 4px; }"
    // 按钮统一样式
    "QPushButton { background-color: #4a6fa5; color: white; border: 1px solid #3a5f95; border-radius: 3px;"
    "  padding: 4px 12px; font-weight: bold; }"
    "QPushButton:hover { background-color: #5a7fb5; }"
    "QPushButton:pressed { background-color: #3a5f85; }"
    "QPushButton:checked { background-color: #2e7d32; border: 1px solid #1b5e20; }"
    "QPushButton:disabled { background-color: #a0a0a0; border: 1px solid #909090; color: #d0d0d0; }"
    // 下拉框
    "QComboBox { background-color: white; border: 1px solid #b0b8c0; border-radius: 2px; padding: 2px 4px; }"
    // 输入框
    "QLineEdit { background-color: white; border: 1px solid #b0b8c0; border-radius: 2px; padding: 2px 4px; }"
    // CheckBox
    "QCheckBox { spacing: 4px; }"
    // 菜单栏
    "QMenuBar { background-color: #e0e4e8; border-bottom: 1px solid #c0c0c0; }"
    "QMenuBar::item:selected { background-color: #4a6fa5; color: white; }"
    // 状态栏
    "QStatusBar { background-color: #e0e4e8; border-top: 1px solid #c0c0c0; }"
  );

#ifdef Q_OS_WIN
  // 设置标题栏深色背景色 (深蓝灰 #2c3e50)
  HWND hwnd = (HWND)this->winId();
  COLORREF captionColor = RGB(0x2c, 0x3e, 0x50);
  COLORREF textColor = RGB(0xff, 0xff, 0xff);
  // DWMWA_CAPTION_COLOR = 35, DWMWA_TEXT_COLOR = 36 (Windows 11+)
  DwmSetWindowAttribute(hwnd, 35, &captionColor, sizeof(captionColor));
  DwmSetWindowAttribute(hwnd, 36, &textColor, sizeof(textColor));
#endif

  uart_core_ = new Uartcore;

  QStringList serialStrList;
  serialStrList = uart_core_->UartPortScan();
  for (int i=0; i<serialStrList.size(); i++) {
     ui->portComboBox->addItem(serialStrList[i]);
  }

  ui->baudComboBox->setCurrentIndex(9); // 115200
  connect(uart_core_, SIGNAL(UartDataReadReadySignal()), this, SLOT(ReadUartData()));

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

  StatusBarInitialization();

  // 初始化自定义发送面板（DockWidget 停靠在右侧）
  custom_send_panel_ = new CustomSendPanel;
  custom_send_dock_ = new QDockWidget(QString::fromUtf8("自定义发送"), this);
  custom_send_dock_->setWidget(custom_send_panel_);
  custom_send_dock_->setAllowedAreas(Qt::RightDockWidgetArea | Qt::BottomDockWidgetArea);
  custom_send_dock_->setMinimumWidth(420);
  addDockWidget(Qt::RightDockWidgetArea, custom_send_dock_);
  custom_send_dock_->hide();
  connect(custom_send_panel_, &CustomSendPanel::sendData, this, &serial::onCustomSendData);

  // 同步 Dock 可见性与按钮状态
  connect(custom_send_dock_, &QDockWidget::visibilityChanged, [this](bool visible) {
    ui->customSendButton->setChecked(visible);
  });

  // 初始化波形显示面板（DockWidget 停靠在底部）
  waveform_panel_ = new WaveformPanel;
  waveform_dock_ = new QDockWidget(QString::fromUtf8("波形显示"), this);
  waveform_dock_->setWidget(waveform_panel_);
  waveform_dock_->setAllowedAreas(Qt::BottomDockWidgetArea | Qt::TopDockWidgetArea | Qt::RightDockWidgetArea);
  waveform_dock_->setMinimumHeight(250);
  waveform_dock_->setMinimumWidth(400);
  addDockWidget(Qt::BottomDockWidgetArea, waveform_dock_);
  waveform_dock_->hide();
}

serial::~serial(){
  if (send_file_) {
    send_file_->close();
    delete send_file_;
    send_file_ = nullptr;
  }
  uart_core_->UnInit();
  delete uart_core_;
  delete ui;
}

void serial::StatusBarInitialization(){
  QStatusBar* bar = ui->statusBar;
  connect_display_ = new QLabel;
  connect_display_->setMinimumSize(200,20);
  connect_display_->setFrameShape(QFrame::NoFrame);
  connect_display_->setFrameShadow(QFrame::Plain);
  connect_display_->setText(tr("Serial Port not connect"));
  connect_display_->setStyleSheet("QLabel { color : black; }");

  serial_info_display_ = new QLabel;
  serial_info_display_->setMinimumSize(400,20);
  serial_info_display_->setFrameShape(QFrame::NoFrame);
  serial_info_display_->setFrameShadow(QFrame::Plain);
  serial_info_display_->setText("");
  serial_info_display_->setStyleSheet("QLabel { color : blue; }");

  rx_display_ = new QLabel;
  rx_display_->setMinimumSize(150,20);
  rx_display_->setFrameShape(QFrame::NoFrame);
  rx_display_->setFrameShadow(QFrame::Plain);
  rx_display_->setText(tr("RX")+": 0");
  rx_display_->setStyleSheet("QLabel { color : black; }");

  tx_display_ = new QLabel;
  tx_display_->setMinimumSize(150,20);
  tx_display_->setFrameShape(QFrame::NoFrame);
  tx_display_->setFrameShadow(QFrame::Plain);
  tx_display_->setText((tr("TX") + ": 0"));
  tx_display_->setStyleSheet("QLabel { color : black; }");

  bar->addWidget(connect_display_);
  bar->addWidget(serial_info_display_);
  bar->addWidget(rx_display_);
  bar->addWidget(tx_display_);
}

void serial::on_send_lineEdit_returnPressed() {
  on_sendButton_clicked();
  ui->send_lineEdit->clear();
}

void serial::on_refreshButton_clicked() {
  ui->portComboBox->clear();
  QStringList serialStrList = uart_core_->UartPortScan();
  for (int i=0; i<serialStrList.size(); i++){
    ui->portComboBox->addItem(serialStrList[i]);
  }
}

std::string serial::ExtractParentheses(const std::string& str) {
    std::size_t start_pos = str.find('(');
    std::size_t end_pos = str.find(')');

    if (start_pos == std::string::npos || end_pos == std::string::npos || start_pos >= end_pos) {
        return "NULL";
    }

    return str.substr(start_pos + 1, end_pos - start_pos - 1);
}

void serial::on_openPortButton_clicked() {
  if (ui->portComboBox->currentText().isEmpty()) {
    PromptBoxOutputText(NO_SERIAL_PORT);
    return;
  }

  std::string uart_name = ExtractParentheses(ui->portComboBox->currentText().toStdString());
  if (uart_name.compare("NULL") == 0) {
    PromptBoxOutputText("uart name NULL");
    return;
  }

  if(is_the_serial_port_open_ == false) {
    if(uart_core_->open(QString::fromStdString(uart_name),
                      ui->baudComboBox->currentText().toInt(),
                      uart_core_->data_bits_,
                      uart_core_->parity_bits_,
                      uart_core_->stop_bits_,
                      uart_core_->flow_control_)) {
      // 关闭下拉列表使能
      ui->portComboBox->setEnabled(false);
      ui->baudComboBox->setEnabled(false);
      ui->refreshButton->setEnabled(false);
      ui->openPortButton_3->setEnabled(false);
      // 修改按钮名称
      ui->openPortButton->setText(tr("Close Port"));
      connect_display_->setText(tr("Port already opended"));
      connect_display_->setStyleSheet("QLabel { color : green; }");

      // 状态栏显示串口配置信息
      QString parityStr;
      switch(uart_core_->parity_bits_) {
        case 0: parityStr = "None"; break;
        case 2: parityStr = "Even"; break;
        case 3: parityStr = "Odd"; break;
        case 4: parityStr = "Space"; break;
        case 5: parityStr = "Mark"; break;
        default: parityStr = "None"; break;
      }
      QString flowStr;
      switch(uart_core_->flow_control_) {
        case 0: flowStr = "None"; break;
        case 1: flowStr = "Hardware"; break;
        case 2: flowStr = "Software"; break;
        default: flowStr = "None"; break;
      }
      QString serialInfo = QString("%1 | %2bps | %3-%4-%5 | Flow:%6")
          .arg(QString::fromStdString(uart_name))
          .arg(ui->baudComboBox->currentText())
          .arg(uart_core_->data_bits_)
          .arg(parityStr)
          .arg(uart_core_->stop_bits_)
          .arg(flowStr);
      serial_info_display_->setText(serialInfo);

      is_the_serial_port_open_ = true;
      custom_send_panel_->setSerialPortOpen(true);
    }
  } else {
    // 关闭串口
    uart_core_->close();
    // 重新开启下拉列表使能
    ui->portComboBox->setEnabled(true);
    ui->baudComboBox->setEnabled(true);
    ui->refreshButton->setEnabled(true);
    ui->openPortButton_3->setEnabled(true);
    // 恢复按钮名称
    ui->openPortButton->setText(tr("Open Port"));
    connect_display_->setText(tr("Port already Closed"));
    connect_display_->setStyleSheet("QLabel { color : black; }");
    serial_info_display_->setText("");

    is_the_serial_port_open_ = false;
    custom_send_panel_->setSerialPortOpen(false);
    // 关闭串口时停止定时发送
    if (auto_send_timer_->isActive()) {
      ui->checkBox_3->setChecked(false);
    }
    // 关闭串口时停止文件发送
    if (is_sending_file_) {
      file_send_timer_->stop();
      is_sending_file_ = false;
      if (send_file_) {
        send_file_->close();
        delete send_file_;
        send_file_ = nullptr;
      }
      ui->sendFileButton->setText("Send File");
      ui->fileSendProgressBar->setVisible(false);
      ui->sendButton->setEnabled(true);
    }
  }
}

void serial::on_sendButton_clicked(){
  QByteArray send_data;
  send_data = ui->send_lineEdit->text().toLatin1();
  if (ui->hexSendCheckBox->checkState()){
    send_data = uart_core_->HexStringToByteArray(send_data);
  }

  if (ui->checkBox_5->checkState()) {
    send_data += "\r\n";
  }

  if (send_data.length() <= 0) {
    ui->recvBrowser->append(tr("input error"));
    return;
  }

  tx_quantity_ += send_data.length();
  tx_display_->setText(tr("TX:")+QString::number(tx_quantity_,10));
  uart_core_->write(send_data);
}

void serial::PromptBoxOutputText(const QString &text){
    ui->recvBrowser->insertPlainText(text+"\n");
}

void serial::UartShowWithTimestamp(QByteArray &display_read_data) {
  // 获取当前时间戳，使用不同颜色显示
  QDateTime currentDateTime = QDateTime::currentDateTime();
  QString timestamp = currentDateTime.toString("yyyy-MM-dd hh:mm:ss");
  QString coloredTimestamp = QString("<span style=\"color:#2E7D32;\">[%1]</span> ").arg(timestamp);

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

    QStringList lines = text.split(QRegExp("\\r\\n|\\n|\\r"));
    for (const QString &line : lines) {
      ui->recvBrowser->append(coloredTimestamp + line);
    }
  }
}

// 读取从自定义串口类获得的数据（缓冲模式）
void serial::ReadUartData() {
  QByteArray read_data = uart_core_->UartBufferRead();
  if (read_data.isEmpty()) return;

  recv_buffer_.append(read_data);
  rx_quantity_ += read_data.length();
  rx_display_->setText(tr("RX") + ": " + QString::number(rx_quantity_, 10));

  // 启动/重启定时器，50ms 内的数据聚合后一次性显示
  if (!display_timer_->isActive()) {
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

  // 去掉 \0
  display_data = display_data.replace(char(0), "");
  if (display_data.isEmpty()) return;

  // 将数据喂给波形面板
  if (waveform_dock_->isVisible()) {
    waveform_panel_->feedRawData(display_data);
  }

  if (!show_timestamp_) {
    if (ui->hexRecvCheckBox->checkState()) {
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
      if (!text.isEmpty()) {
        QStringList lines = text.split(QRegExp("\\r\\n|\\n|\\r"));
        for (const QString &line : lines) {
          ui->recvBrowser->append(line);
        }
      }
    }
  } else {
    UartShowWithTimestamp(display_data);
  }

  uart_core_->UartReadBufferClean();
}

void serial::on_checkBox_3_stateChanged(int state) {
  if (state == Qt::Checked) {
    if (!is_the_serial_port_open_) {
      QMessageBox::warning(this, QString::fromUtf8("提示"),
        QString::fromUtf8("串口未打开，无法启动定时发送"));
      ui->checkBox_3->setChecked(false);
      return;
    }
    int interval = ui->lineEdit->text().toInt();
    if (interval <= 0) {
      QMessageBox::warning(this, QString::fromUtf8("提示"),
        QString::fromUtf8("请输入有效的定时间隔（大于0）"));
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
  on_sendButton_clicked();
}

void serial::on_clearTextButton_clicked(){
  ui->recvBrowser->clear();
  ui->recvBrowser->moveCursor(QTextCursor::Start);
  ui->send_lineEdit->clear();
  rx_display_->setText(tr("RX")+": 0");
  tx_display_->setText((tr("TX") + ": 0"));
}

void serial::on_actionExit_triggered(){
  QApplication* app = qApp;
  app->exit(0);
}

void serial::on_actionPreferences_triggered(){
  qDebug() << "on_actionPreferences_triggered:" << endl;
  bool ok;
  QFont font = QFontDialog::getFont(&ok, this->font(), this);
  if (ok) {
    ui->recvBrowser->setFont(font);
  }
}

void serial::on_actionShowTimestamp_triggered(){
  show_timestamp_ = !show_timestamp_;
  qDebug() << "on_actionShowTimestamp_triggered:" << show_timestamp_ << endl;
  if (show_timestamp_) {
    ui->recvBrowser->append("open show_timestamp");
  } else {
    ui->recvBrowser->append("close show_timestamp");
  }
}

void serial::on_actionAboutInfo_triggered(){
  QMessageBox::about(this, QString::fromUtf8("关于"),
    QString::fromUtf8(
      "<h3>串口调试助手</h3>"
      "<p>版本: %1</p>"
      "<p>作者: QtSerial</p>"
      "<p>基于 Qt 开发的串口调试工具</p>"
    ).arg(APP_VERSION));
}

void serial::on_actionCustomSend_triggered(){
  if (custom_send_dock_->isVisible()) {
    custom_send_dock_->hide();
  } else {
    custom_send_dock_->show();
  }
}

void serial::on_actionWaveform_triggered(){
  if (waveform_dock_->isVisible()) {
    waveform_dock_->hide();
  } else {
    waveform_dock_->show();
  }
}

void serial::on_customSendButton_clicked(){
  if (custom_send_dock_->isVisible()) {
    custom_send_dock_->hide();
  } else {
    custom_send_dock_->show();
  }
}

void serial::onCustomSendData(const QByteArray &data){
  if (!is_the_serial_port_open_) {
    PromptBoxOutputText(QString::fromUtf8("串口未打开，无法发送"));
    return;
  }
  QByteArray sendData = data;
  tx_quantity_ += sendData.length();
  tx_display_->setText(tr("TX:")+QString::number(tx_quantity_,10));
  uart_core_->write(sendData);
}

void serial::on_openPortButton_3_clicked(){
  UartSetting uart_setting;

  uart_setting.UartSettingSetUartcore(uart_core_);
  uart_setting.AddAvailableSerialPortsToBox(uart_core_);
  uart_setting.exec();

  if(!uart_core_->serial_name_.isEmpty()){
    ui->portComboBox->setCurrentText(uart_core_->serial_name_);
  }

  QString string_baud_rate = QString::number(uart_core_->baud_rate_);
  qDebug() << "string_baud_rate:" << string_baud_rate;
  int index = ui->baudComboBox->findText(string_baud_rate);
  if (index == -1) {
    // 如果项不存在，则添加它
    ui->baudComboBox->addItem(string_baud_rate);
  }

  ui->baudComboBox->setCurrentText(string_baud_rate) ;
}

void serial::on_sendFileButton_clicked() {
  if (is_sending_file_) {
    // 正在发送中，点击取消发送
    file_send_timer_->stop();
    is_sending_file_ = false;
    if (send_file_) {
      send_file_->close();
      delete send_file_;
      send_file_ = nullptr;
    }
    ui->sendFileButton->setText("Send File");
    ui->fileInfoLabel->setText(QString::fromUtf8("文件发送已取消"));
    ui->fileSendProgressBar->setVisible(false);
    ui->sendButton->setEnabled(true);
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

  // 显示进度条并开始发送
  ui->fileSendProgressBar->setVisible(true);
  ui->fileSendProgressBar->setValue(0);
  ui->sendFileButton->setText("Cancel");
  ui->sendButton->setEnabled(false);
  is_sending_file_ = true;

  // 使用定时器分包发送，每次发送一包后等 10ms，避免阻塞 UI
  file_send_timer_->start(10);
}

void serial::onFileSendTimerTimeout() {
  if (!send_file_ || !is_sending_file_) {
    file_send_timer_->stop();
    return;
  }

  if (!is_the_serial_port_open_) {
    file_send_timer_->stop();
    is_sending_file_ = false;
    send_file_->close();
    delete send_file_;
    send_file_ = nullptr;
    ui->sendFileButton->setText("Send File");
    ui->fileInfoLabel->setText(QString::fromUtf8("串口已关闭，发送中断"));
    ui->fileSendProgressBar->setVisible(false);
    ui->sendButton->setEnabled(true);
    return;
  }

  // 每次发送 512 字节
  static const int CHUNK_SIZE = 512;
  QByteArray chunk = send_file_->read(CHUNK_SIZE);

  if (chunk.isEmpty()) {
    // 文件发送完毕
    file_send_timer_->stop();
    is_sending_file_ = false;
    send_file_->close();
    delete send_file_;
    send_file_ = nullptr;

    ui->fileSendProgressBar->setValue(100);
    ui->fileInfoLabel->setText(ui->fileInfoLabel->text() +
      QString::fromUtf8(" - 发送完成"));
    ui->sendFileButton->setText("Send File");
    ui->sendButton->setEnabled(true);
    return;
  }

  tx_quantity_ += chunk.length();
  tx_display_->setText(tr("TX:") + QString::number(tx_quantity_, 10));
  uart_core_->write(chunk);

  file_sent_size_ += chunk.length();
  int progress = static_cast<int>((file_sent_size_ * 100) / file_total_size_);
  ui->fileSendProgressBar->setValue(progress);
}

void serial::on_portComboBox_activated(const QString &arg1){
  uart_core_->serial_name_ = arg1;
}
}
