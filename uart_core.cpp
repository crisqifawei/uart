#include "uart_core.h"
#include <QThread>
#include <QTextStream>
#include <cstdio>
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStandardPaths>

static QString defaultReceiveLogDirectory() {
  QString basePath = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
  if (basePath.isEmpty()) basePath = QDir::homePath();
  return QDir(basePath).absoluteFilePath("UartDebugAssistant/Logs");
}

QString UART_PATH_FILE = defaultReceiveLogDirectory();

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
  for (const QSerialPortInfo &info : QSerialPortInfo::availablePorts()) {
    const QString portName = info.portName().trimmed();
    if (portName.isEmpty()) continue;
#ifdef Q_OS_MACOS
    if (portName.startsWith("tty.", Qt::CaseInsensitive)) continue;
#endif
    // 与设备管理器“端口名”口径一致，只返回 COMx / cu.* 等端口名。
    // 设备描述仅作为界面提示，不参与打开串口。
    if (!serial_list.contains(portName, Qt::CaseInsensitive)) {
      serial_list.append(portName);
    }
  }
  return serial_list;
}

bool Uartcore::open(QString serial_name, int baud_rate, int data_bit, int parity_bit, int stop_bit, int flow_control) {
  last_error_.clear();
  if (!serial_port_) {
    last_error_ = QString::fromUtf8("串口对象不可用");
    return false;
  }
  if (serial_port_->isOpen()) serial_port_->close();

  serial_port_->setPortName(serial_name);
  auto settingFailed = [this](const QString &setting) {
    const QString detail = serial_port_->errorString();
    last_error_ = QString::fromUtf8("不支持的串口参数：") + setting;
    if (!detail.isEmpty()) last_error_ += QString::fromUtf8("（") + detail + QString::fromUtf8("）");
    return false;
  };
  if (!serial_port_->setBaudRate(baud_rate)) return settingFailed(QString::fromUtf8("波特率"));
  if (!serial_port_->setDataBits(static_cast<QSerialPort::DataBits>(data_bit)))
    return settingFailed(QString::fromUtf8("数据位"));
  if (!serial_port_->setParity(static_cast<QSerialPort::Parity>(parity_bit)))
    return settingFailed(QString::fromUtf8("校验位"));
  if (!serial_port_->setStopBits(static_cast<QSerialPort::StopBits>(stop_bit)))
    return settingFailed(QString::fromUtf8("停止位"));
  if (!serial_port_->setFlowControl(static_cast<QSerialPort::FlowControl>(flow_control)))
    return settingFailed(QString::fromUtf8("流控"));

  if (!serial_port_->open(QIODevice::ReadWrite)) {
    last_error_ = serial_port_->errorString();
    if (last_error_.isEmpty()) last_error_ = QString::fromUtf8("操作系统拒绝打开该串口");
    return false;
  }

  SaveFileInit(serial_name, UART_PATH_FILE);
  if (save_received_data_) EnsureReceiveLogOpen();
  return true;
}

void Uartcore::SaveFileInit(const QString &serial_name, const QString &folder_path) {
  if (save_file_.isOpen()) save_file_.close();

  QString safeSerialName = serial_name;
  safeSerialName.replace(QRegularExpression("[\\\\/:*?\"<>|]"), "_");
  const QString fileName = safeSerialName + "_" +
      QDateTime::currentDateTime().toString("yyyy-MM-dd-hh-mm-ss") + "_File.txt";
  QDir dir(folder_path);
  if (!dir.exists() && !dir.mkpath(".")) {
    emit ReceiveLogErrorSignal(
        QString::fromUtf8("无法创建接收日志目录: ") + dir.absolutePath());
    save_file_.setFileName(QString());
    return;
  }
  save_file_.setFileName(dir.absoluteFilePath(fileName));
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
  if (save_file_.fileName().isEmpty()) return QString();
  return QFileInfo(save_file_.fileName()).absoluteFilePath();
}

QString Uartcore::receiveLogDirectory() const {
  if (!save_file_.fileName().isEmpty()) return QFileInfo(save_file_.fileName()).absolutePath();
  return QDir(UART_PATH_FILE).absolutePath();
}

QString Uartcore::errorString() const {
  return last_error_.isEmpty() ? QString::fromUtf8("未知错误") : last_error_;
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
  int written = 0;
  if (!ring_buffer_.write(data.constData(), data.size(), &written)) {
    const int dropped = data.size() - qMax(0, written);
    if (dropped > 0) {
      qWarning() << "串口接收缓冲区已满，丢弃" << dropped << "字节";
      emit ReceiveOverflowSignal(dropped);
    }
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
  compact.remove(QRegularExpression("0[xX]"));
  compact.remove(QRegularExpression("[\\s,;:_-]"));

  if (compact.isEmpty()) return QByteArray();
  if (compact.size() % 2 != 0 || !QRegularExpression("^[0-9A-Fa-f]+$").match(compact).hasMatch()) {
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
