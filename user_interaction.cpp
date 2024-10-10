#include "uart_interaction.h"
#include "uart_setting.h"
#include "ui_uart_interface.h"
namespace UartNamespace {
serial::serial(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::serial){
  ui->setupUi(this);
  ui->retranslateUi(this);

  // 初始化串口
  uart_core_ = new Uartcore;

  // 寻找可用串口
  QStringList serialStrList;
  serialStrList = uart_core_->UartPortScan();
  for (int i=0; i<serialStrList.size(); i++) {
     ui->portComboBox->addItem(serialStrList[i]); // 在comboBox那添加串口号
  }

  // 默认设置波特率为115200（第5项）
  ui->baudComboBox->setCurrentIndex(5);
  // 当下位机中有数据发送过来时就会响应这个槽函数
  connect(uart_core_, SIGNAL(UartDataReadReadySignal()), this, SLOT(ReadUartData()));

  StatusBarInitialization();

  //  ui->openPortButton->setStyleSheet("QPushButton { background-color: #F8F8FF; }"
  //                                    "QPushButton::hover { background-color: #2E8B57; }"
  //                                    "QPushButton::pressed { background-color: #3CB371; }");
}

serial::~serial(){
  uart_core_->UnInit();
  delete uart_core_;
  delete ui;
}

void serial::StatusBarInitialization(){
  QStatusBar* bar = ui->statusBar;
  rx_display_ = new QLabel;
  rx_display_->setMinimumSize(300,20);
  rx_display_->setFrameShape(QFrame::NoFrame);
  rx_display_->setFrameShadow(QFrame::Plain);
  rx_display_->setText(tr("RX")+": 0");
  rx_display_->setStyleSheet("QLabel { color : black; }");

  tx_display_ = new QLabel;
  tx_display_->setMinimumSize(300,20);
  tx_display_->setFrameShape(QFrame::NoFrame);
  tx_display_->setFrameShadow(QFrame::Plain);
  tx_display_->setText((tr("TX") + ": 0"));
  tx_display_->setStyleSheet("QLabel { color : black; }");

  connect_display_ = new QLabel;
  connect_display_->setMinimumSize(300,20);
  connect_display_->setFrameShape(QFrame::NoFrame);
  connect_display_->setFrameShadow(QFrame::Plain);
  connect_display_->setText(tr("Serial Port not connect"));
  connect_display_->setStyleSheet("QLabel { color : black; }");

  bar->addWidget(connect_display_);
  bar->addWidget(rx_display_);
  bar->addWidget(tx_display_);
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

      is_the_serial_port_open_ = true;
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

    is_the_serial_port_open_ = false;
  }
}

void serial::on_sendButton_clicked(){
  QByteArray send_data;
  send_data = ui->sendTextEdit->toPlainText().toLatin1();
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
  uart_core_->send_data(send_data);
}

void serial::PromptBoxOutputText(const QString &text){
    ui->recvBrowser->insertPlainText(text+"\n");
}

// 读取从自定义串口类获得的数据
void serial::ReadUartData() {
  //ui->recvTextEdit->moveCursor(QTextCursor::End);
  qDebug() << uart_core_->UartBufferRead().length();
  qDebug() << uart_core_->UartBufferRead();
  if(ui->hexRecvCheckBox->checkState()){
    ui->recvBrowser->append(uart_core_->UartBufferRead().toHex());
  }else{
    ui->recvBrowser->append(uart_core_->UartBufferRead());
  }
  rx_quantity_ += uart_core_->UartBufferRead().length();
  rx_display_->setText(tr("RX")+": "+QString::number(rx_quantity_,10));
  //ui->recvBrowser->moveCursor(QTextCursor::End); // 在末尾移动光标一格

  uart_core_->UartReadBufferClean();
}

void serial::on_clearTextButton_clicked(){
  ui->recvBrowser->clear();
  ui->recvBrowser->moveCursor(QTextCursor::Start);
  ui->sendTextEdit->clear();
}

void serial::on_actionExit_triggered(){
  QApplication* app = qApp;
  app->exit(0);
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

void serial::on_portComboBox_activated(const QString &arg1){
  uart_core_->serial_name_ = arg1;
}
}
