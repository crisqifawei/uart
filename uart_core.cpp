#include "uart_core.h"

Uartcore::Uartcore(){
  serial_port_ = new QSerialPort;
}

QStringList Uartcore::UartPortScan() {
  QStringList serial_list;
  foreach(const QSerialPortInfo &info, QSerialPortInfo::availablePorts()){
    qDebug() << info.description() + '(' + info.portName() + ')';
    serial_list.append(info.description() + '(' + info.portName() + ')');
  }
  return serial_list;
}

// 打开串口
bool Uartcore::open(QString serialName, int baud_rate, int data_bit, int parity_bit, int stop_bit, int flow_control) {
  serial_port_->setPortName(serialName);
  if (serial_port_->open(QIODevice::ReadWrite)) {
    serial_port_->setBaudRate(baud_rate);
    serial_port_->setDataBits((QSerialPort::DataBits)data_bit );
    serial_port_->setParity((QSerialPort::Parity)parity_bit );
    serial_port_->setStopBits((QSerialPort::StopBits)stop_bit );
    serial_port_->setFlowControl((QSerialPort::FlowControl)flow_control );
    serial_port_->setReadBufferSize(0);//設置緩衝區大小為無窮大
    connect(serial_port_, SIGNAL(readyRead()), this, SLOT(ReadUpperCpuUartData()));
    connect(serial_port_, SIGNAL(readyRead()), this, SIGNAL(UartDataReadReadySignal()));
    return true;
  }

  return false;
}

// 关闭串口
void Uartcore::close() {
  serial_port_->clear();
  serial_port_->close();
}

// 发送数据给下位机
void Uartcore::send_data(QByteArray &data){
  serial_port_->write(data);
}

// 读取下位机发来数据
void Uartcore::ReadUpperCpuUartData() {
  uart_read_array_.append(serial_port_->readAll());
  qDebug()<<"read:" << uart_read_array_;
}

// 获得读取数据缓冲区
QByteArray Uartcore::UartReadBuffer() {
  return uart_read_array_;
}

void Uartcore::UartReadBufferClean(){
  uart_read_array_.clear();
}

QByteArray Uartcore::HexStringToByteArray(QString HexString)
{
  bool ok;
  QByteArray data;
  HexString = HexString.trimmed();
  HexString = HexString.simplified();
  QStringList sl = HexString.split(" ");

  foreach (QString s, sl){
    if(!s.isEmpty()){
      char c = static_cast<char>(s.toInt(&ok, 16) & 0xFF);
      if(ok){
        data.append(c);
      } else {
        QMessageBox::warning(nullptr, tr("Error: "),
        QString(tr("Illegal hex string:"))+ QString(" \"%1\"").arg(s));
      }
    }
  }
  return data;
}

