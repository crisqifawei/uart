#include "uart_setting.h"
#include "uart_interaction.h"
#include "ui_uart_setting.h"
namespace UartNamespace {
UartSetting::UartSetting(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::UartSetting){
  ui->setupUi(this);

  // 设置默认值
  ui->baudRateComboBox->setCurrentText("115200");
  ui->bitComboBox->setCurrentIndex(3);   // 8
  ui->stopComboBox->setCurrentIndex(0);  // 1
  ui->parityComboBox->setCurrentIndex(0); // None
  ui->flowctrComboBox->setCurrentIndex(0); // None
}

void UartSetting::AddAvailableSerialPortsToBox(Uartcore* serial_core) {
  QStringList serial_list = serial_core->UartPortScan();
  for (int i=0; i<serial_list.size(); i++){
    ui->comComboBox->addItem(serial_list[i]);
  }
}

UartSetting::~UartSetting(){
  delete ui;
}

void UartSetting::on_buttonBox_accepted(){
  uart_core_->serial_name_ = ui->comComboBox->currentText();
  uart_core_->baud_rate_ = ui->baudRateComboBox->currentText().toInt();
  uart_core_->data_bits_ = ui->bitComboBox->currentText().toInt();

  // Parity: None=0, Even=2, Odd=3, Space=4, Mark=5
  int parityIndex = ui->parityComboBox->currentIndex();
  switch (parityIndex) {
    case 0: uart_core_->parity_bits_ = 0; break; // None
    case 1: uart_core_->parity_bits_ = 2; break; // Even
    case 2: uart_core_->parity_bits_ = 3; break; // Odd
    case 3: uart_core_->parity_bits_ = 4; break; // Space
    case 4: uart_core_->parity_bits_ = 5; break; // Mark
    default: uart_core_->parity_bits_ = 0; break;
  }

  // Stop Bits: 1=1, 1.5=3, 2=2
  int stopIndex = ui->stopComboBox->currentIndex();
  switch (stopIndex) {
    case 0: uart_core_->stop_bits_ = 1; break; // 1
    case 1: uart_core_->stop_bits_ = 3; break; // 1.5
    case 2: uart_core_->stop_bits_ = 2; break; // 2
    default: uart_core_->stop_bits_ = 1; break;
  }

  // Flow Control: None=0, Hardware=1, Software=2
  uart_core_->flow_control_ = ui->flowctrComboBox->currentIndex();

  qDebug()<< "serial_name_:" <<uart_core_->serial_name_;
  qDebug()<< "baud_rate_:" <<uart_core_->baud_rate_;
  qDebug()<< "data_bits_:" <<uart_core_->data_bits_;
  qDebug()<< "parity_bits_:" <<uart_core_->parity_bits_;
  qDebug()<< "stop_bits_:" <<uart_core_->stop_bits_;
  qDebug()<< "flow_control_:" <<uart_core_->flow_control_;
}
}

