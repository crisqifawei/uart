#include "uart_setting.h"
#include "uart_interaction.h"
#include "ui_uart_setting.h"

setting::setting(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::setting){
  ui->setupUi(this);
}

void setting::AddAvailableSerialPortsToBox(Uartcore* serial_core) {
  QStringList serial_list = serial_core->SerialPortScan();
  for (int i=0; i<serial_list.size(); i++){
    ui->comComboBox->addItem(serial_list[i]);
  }
}

setting::~setting(){
  delete ui;
}

void setting::on_buttonBox_accepted(){
  uart_core_->serial_name_ = ui->comComboBox->currentText();
  uart_core_->baud_rate_ = ui->baudComboBox->currentText().toInt();
  uart_core_->data_bits_ = ui->bitComboBox->currentText().toInt();
  uart_core_->parity_bits_ = ui->parityComboBox->currentText().toInt();
  uart_core_->stop_bits_ = ui->stopComboBox->currentText().toInt();
  uart_core_->flow_control_ = ui->flowctrComboBox->currentText().toInt();
  qDebug()<< "serial_name_:" <<uart_core_->serial_name_;
  qDebug()<< "baud_rate_:" <<uart_core_->baud_rate_;
  qDebug()<< "data_bits_:" <<uart_core_->data_bits_;
  qDebug()<< "parity_bits_:" <<uart_core_->parity_bits_;
  qDebug()<< "stop_bits_:" <<uart_core_->stop_bits_;
  qDebug()<< "flow_control_:" <<uart_core_->flow_control_;
}

