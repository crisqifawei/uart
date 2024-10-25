#ifndef SERIAL_H
#define SERIAL_H

#include <QMainWindow>
#include "uart_core.h"
#include "qserialport.h"

namespace Ui {
class serial;
}
namespace UartNamespace {
class Uartcore;
}
namespace UartNamespace {
class serial : public QMainWindow
{
  Q_OBJECT

  #define NO_SERIAL_PORT tr("No Available Serial Port")

public:
  explicit serial(QWidget *parent = 0);
  ~serial();

private slots:
  void on_refreshButton_clicked();
  void on_openPortButton_clicked();
  void on_sendButton_clicked();
  void ReadUartData();
  void on_clearTextButton_clicked();
  void on_actionExit_triggered();
  void on_actionPreferences_triggered();
  void on_actionShowTimestamp_triggered();
  void on_openPortButton_3_clicked();
  void on_portComboBox_activated(const QString &arg1);

  void on_send_lineEdit_returnPressed();

private:
  void PromptBoxOutputText(const QString &text);
  void StatusBarInitialization();
  std::string ExtractParentheses(const std::string& str);
  void UartShowWithTimestamp(QByteArray &display_read_data);

private:
  Ui::serial *ui;
  Uartcore *uart_core_;
  QLabel* rx_display_;
  QLabel* tx_display_;
  QLabel* connect_display_;
  qint64 rx_quantity_ = 0;
  qint64 tx_quantity_ = 0;
  bool is_the_serial_port_open_ = false;
  bool show_timestamp_ = false;
};
}
#endif // SERIAL_H
