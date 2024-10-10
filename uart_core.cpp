#include "uart_core.h"
#include <QThread>
#include <QTextStream>
#include <cstdio>
namespace UartNamespace {
Uartcore::Uartcore(QObject *parent) : QObject(parent){
  serial_port_ = new QSerialPort;
  (void)parent;

  Worker *worker = new Worker;
  worker->SetUartCoreObj(this);
  worker->moveToThread(&workerThread);
  //operate信号发射后启动线程工作
  connect(this, SIGNAL(operate(const int)), worker, SLOT(doWork(int)));
  //该线程结束时销毁
  connect(&workerThread, &QThread::finished, worker, &QObject::deleteLater);
  //线程结束后发送信号，对结果进行处理
  connect(worker, SIGNAL(resultReady(int)), this, SLOT(handleResults(int)));
  //启动线程
  workerThread.start();
  //发射信号，开始执行
  qDebug()<<"emit the signal to workerThread execute!---------------------------------";
  qDebug()<<"     current thread ID:"<<QThread::currentThreadId()<<'\n';
  emit operate(0);
}

Uartcore::~Uartcore() {
  workerThread.quit();
  workerThread.wait();
  qDebug()<<"~Uartcore" << endl;
}

void Uartcore::UnInit() {
//  delete serial_port_;
//  serial_port_ = nullptr;
  qDebug()<<"UnInit" << endl;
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
    //serial_port_->setReadBufferSize(0);//設置緩衝區大小為無窮大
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
//  //QThread::msleep(1000);
//  char read[32];
//  size_t read_length = serial_port_->read((char*)read, sizeof(read));
//  //m_queue.enqueue(data);
//  //uart_read_array_.append(serial_port_->readAll());
//  qDebug()<<"read_length:" << read_length;
//  qDebug()<<"+=======================================" << endl;
//  for (size_t i = 0; i < read_length; i++) {
//    putchar(read[i]);
//  }
//  qDebug()<<"1=======================================" << endl;
  const QByteArray data = serial_port_->readAll();
  size_t data_length = data.size();
  qDebug()<<"read_length:" << data_length;
  for (size_t i = 0; i < data_length; i++) {
    putchar(data[i]);
    m_queue.enqueue(data[i]);
  }
  emit operate(UART_READ_BIT);
}

int Uartcore::UareQueueRead(char &data) {
  if (!m_queue.isEmpty()) {
    data = m_queue.dequeue();
    return QUEUE_SUCCESS;
  }
  return QUEUE_EMPTY;
}

// 获得读取数据缓冲区
void Uartcore::UartBufferWrite(char ch) {
  uart_buffer.append(ch);
}

void Uartcore::UartBufferReady() {
  emit UartDataReadReadySignal();
}

// 获得读取数据缓冲区
QByteArray Uartcore::UartBufferRead() {
  return uart_buffer;
}

void Uartcore::UartReadBufferClean(){
  uart_buffer.clear();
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
}
