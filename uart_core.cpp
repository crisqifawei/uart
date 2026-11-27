#include "uart_core.h"
#include <QThread>
#include <QTextStream>
#include <cstdio>
#include <QDir>

QString UART_PATH_FILE = "./UartDebugFile";

namespace UartNamespace {
Uartcore::Uartcore(QObject *parent) : QObject(parent), ring_buffer_(UART_RING_BUFFER_SIZE){
  serial_port_ = new QSerialPort(this);
  connect(serial_port_, &QSerialPort::readyRead,
          this, &Uartcore::ReadUpperCpuUartData);
  connect(serial_port_, QOverload<QSerialPort::SerialPortError>::of(&QSerialPort::errorOccurred),
          this, [this](QSerialPort::SerialPortError error) {
    if (error != QSerialPort::NoError) {
      emit SerialErrorSignal(static_cast<int>(error), serial_port_->errorString());
    }
  });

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
}

void Uartcore::UnInit() {
  if (serial_port_) {
    if (serial_port_->isOpen()) {
      serial_port_->close();
    }
    serial_port_ = nullptr;
  }
}

QStringList Uartcore::UartPortScan() {
  QStringList serial_list;
  foreach(const QSerialPortInfo &info, QSerialPortInfo::availablePorts()){
    qDebug() << info.description() + '(' + info.portName() + ')';
    serial_list.append(info.description() + '(' + info.portName() + ')');
  }
  return serial_list;
}

bool Uartcore::open(QString serial_name, int baud_rate, int data_bit, int parity_bit, int stop_bit, int flow_control) {
  if (!serial_port_) return false;
  if (serial_port_->isOpen()) serial_port_->close();

  serial_port_->setPortName(serial_name);
  if (!serial_port_->setBaudRate(baud_rate) ||
      !serial_port_->setDataBits(static_cast<QSerialPort::DataBits>(data_bit)) ||
      !serial_port_->setParity(static_cast<QSerialPort::Parity>(parity_bit)) ||
      !serial_port_->setStopBits(static_cast<QSerialPort::StopBits>(stop_bit)) ||
      !serial_port_->setFlowControl(static_cast<QSerialPort::FlowControl>(flow_control))) {
    return false;
  }

  if (!serial_port_->open(QIODevice::ReadWrite)) {
    return false;
  }

  SaveFileInit(serial_name, UART_PATH_FILE);
  if (save_received_data_) EnsureReceiveLogOpen();
  return true;
}

void Uartcore::SaveFileInit(QString serial_name, QString &folder_path) {
  if (save_file_.isOpen()) save_file_.close();
  QDateTime currentDateTime = QDateTime::currentDateTime();
  QString file_name = serial_name + "_" + currentDateTime.toString("yyyy-MM-dd-hh-mm-ss") + "_File.txt";
  // 确保文件夹路径以斜杠开头和结尾
  if (!folder_path.endsWith("/")) {
    folder_path += "/";
  }

  // 构建完整的文件路径
  QString filePath = folder_path + file_name;

  // 确保文件夹存在，如果不存在则创建
  QDir dir(folder_path);
  if (!dir.exists()) {
    if (!dir.mkpath(".")) {
      emit ReceiveLogErrorSignal(QString::fromUtf8("无法创建接收日志目录: ") + folder_path);
      save_file_.setFileName(QString());
      return;
    }
  }
  save_file_.setFileName("./" + filePath);
}

void Uartcore::close() {
  if (save_file_.isOpen()) save_file_.close();
  if (!serial_port_ || !serial_port_->isOpen()) return;
  serial_port_->clear();
  serial_port_->close();
}

qint64 Uartcore::write(const QByteArray &data){
  if (!serial_port_ || !serial_port_->isOpen()) return -1;
  return serial_port_->write(data);
}

bool Uartcore::isOpen() const {
  return serial_port_ && serial_port_->isOpen();
}

void Uartcore::setSaveReceivedData(bool enabled) {
  save_received_data_ = enabled;
  if (!enabled) {
    if (save_file_.isOpen()) save_file_.close();
  } else if (isOpen()) {
    EnsureReceiveLogOpen();
  }
}

bool Uartcore::saveReceivedData() const {
  return save_received_data_;
}

QString Uartcore::receiveLogFilePath() const {
  return save_file_.fileName();
}

bool Uartcore::setDataTerminalReady(bool enabled) {
  return serial_port_ && serial_port_->isOpen() && serial_port_->setDataTerminalReady(enabled);
}

bool Uartcore::setRequestToSend(bool enabled) {
  return serial_port_ && serial_port_->isOpen() && serial_port_->setRequestToSend(enabled);
}

QSerialPort::PinoutSignals Uartcore::pinoutSignals() {
  if (!serial_port_ || !serial_port_->isOpen()) return QSerialPort::NoSignal;
  return serial_port_->pinoutSignals();
}

bool Uartcore::EnsureReceiveLogOpen() {
  if (!save_received_data_) return false;
  if (save_file_.isOpen()) return true;
  if (save_file_.fileName().isEmpty()) {
    save_received_data_ = false;
    emit ReceiveLogErrorSignal(QString::fromUtf8("接收日志文件路径无效"));
    return false;
  }
  if (save_file_.open(QIODevice::WriteOnly | QIODevice::Append)) return true;

  save_received_data_ = false;
  emit ReceiveLogErrorSignal(QString::fromUtf8("无法写入接收日志: ") + save_file_.fileName());
  return false;
}

void Uartcore::SaveUartReadDataToFile(const QByteArray data, size_t data_length) {
  if (data_length == 0 || !EnsureReceiveLogOpen()) return;
  const qint64 expected = static_cast<qint64>(data_length);
  if (save_file_.write(data.constData(), expected) == expected) return;

  const QString path = save_file_.fileName();
  save_file_.close();
  save_received_data_ = false;
  emit ReceiveLogErrorSignal(QString::fromUtf8("接收日志写入不完整: ") + path);
}

// 读取下位机发来数据
void Uartcore::ReadUpperCpuUartData() {
  const QByteArray data = serial_port_->readAll();
  size_t data_length = data.size();
  if (data_length == 0) return;
  qDebug()<<"ReadUpperCpuUartData size:" << data_length;
  SaveUartReadDataToFile(data, data_length);
  UartBufferWrite(data);
  emit UartDataReadReadySignal();
}

void Uartcore::UartBufferWrite(QByteArray data) {
  if (!ring_buffer_.write(data, data.size())) {
    qWarning() << "串口接收缓冲区已满，丢弃" << data.size() << "字节";
  }
}

void Uartcore::UartBufferReady() {
  emit UartDataReadReadySignal();
}

QByteArray Uartcore::UartBufferRead() {
  QByteArray read;
  char chunk[4096];
  while (!ring_buffer_.isEmpty()) {
    int readLength = static_cast<int>(sizeof(chunk));
    if (!ring_buffer_.read(chunk, readLength)) break;
    read.append(chunk, readLength);
  }
  return read;
}

void Uartcore::UartReadBufferClean(){

}

QByteArray Uartcore::HexStringToByteArray(QString hexString)
{
  QString compact = hexString.trimmed();
  compact.remove(QRegExp("0[xX]"));
  compact.remove(QRegExp("[\\s,;:_-]"));

  if (compact.isEmpty()) return QByteArray();
  if (compact.size() % 2 != 0 || !QRegExp("[0-9A-Fa-f]+").exactMatch(compact)) {
    QMessageBox::warning(nullptr, tr("Error"),
      tr("Illegal hex string: \"%1\". Use byte pairs such as AA 55 or AA55.").arg(hexString));
    return QByteArray();
  }

  QByteArray data;
  data.reserve(compact.size() / 2);
  for (int i = 0; i < compact.size(); i += 2) {
    bool ok = false;
    const int value = compact.mid(i, 2).toInt(&ok, 16);
    if (!ok) return QByteArray();
    data.append(static_cast<char>(value));
  }
  return data;
}
}
