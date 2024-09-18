#ifndef UARTCORE_H
#define UARTCORE_H
#include <QObject>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QMessageBox>
#include <QDebug>

#include <iostream>
#include <string>
#include <sstream>

namespace patch
{
    template < typename T > std::string to_string( const T& n )
    {
        std::ostringstream stm ;
        stm << n ;
        return stm.str() ;
    }
}


class Uartcore:public QObject
{
    Q_OBJECT

public:
    Uartcore();
    QStringList UartPortScan();
    bool open(QString serialName, int baudRate, int data_bit, int parity_bit, int stop_bit, int flow_control);
    void close();
    void send_data(QByteArray &data);
    QByteArray UartReadBuffer();
    void UartReadBufferClean();
    QByteArray HexStringToByteArray(QString HexString);

public:
    QString serial_name_;
    int baud_rate_      = 115200;
    int data_bits_      = 8;
    int parity_bits_    = 0;
    int stop_bits_      = 1;
    int flow_control_   = 0;

signals:
    void UartDataReadReadySignal();

public slots:
    void ReadUpperCpuUartData();

private:
    QSerialPort *serial_port_ = nullptr;
    QByteArray uart_read_array_;
};
#endif // UARTCORE_H

