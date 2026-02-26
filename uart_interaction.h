#ifndef SERIAL_H
#define SERIAL_H

#include <QMainWindow>
#include <QDockWidget>
#include <QTimer>
#include <QFile>
#include <QFileDialog>
#include <QProgressBar>
#include "uart_core.h"
#include "qserialport.h"
#include "custom_send_panel.h"
#include "waveform_panel.h"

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
  #define APP_VERSION "V1.0.2"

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
  void on_actionAboutInfo_triggered();
  void on_actionCustomSend_triggered();
  void on_customSendButton_clicked();
  void onCustomSendData(const QByteArray &data);
  void on_openPortButton_3_clicked();
  void on_portComboBox_activated(const QString &arg1);

  void on_send_lineEdit_returnPressed();
  void onDisplayTimerTimeout();
  void on_checkBox_3_stateChanged(int state);
  void onAutoSendTimerTimeout();
  void on_sendFileButton_clicked();
  void onFileSendTimerTimeout();
  void on_actionWaveform_triggered();

private:
  void PromptBoxOutputText(const QString &text);
  void StatusBarInitialization();
  std::string ExtractParentheses(const std::string& str);
  void UartShowWithTimestamp(QByteArray &display_read_data);
  void DisplayBufferedData();

private:
  Ui::serial *ui;
  Uartcore *uart_core_;
  QLabel* rx_display_;
  QLabel* tx_display_;
  QLabel* connect_display_;
  QLabel* serial_info_display_;
  qint64 rx_quantity_ = 0;
  qint64 tx_quantity_ = 0;
  bool is_the_serial_port_open_ = false;
  bool show_timestamp_ = true;
  QDockWidget *custom_send_dock_;
  CustomSendPanel *custom_send_panel_;
  QDockWidget *waveform_dock_;
  WaveformPanel *waveform_panel_;
  QByteArray recv_buffer_;       // 接收数据聚合缓冲
  QTimer *display_timer_;        // 显示定时器，聚合碎片数据
  QTimer *auto_send_timer_;      // 定时自动发送定时器
  // 文件发送相关
  QFile *send_file_ = nullptr;
  QTimer *file_send_timer_;      // 文件分包发送定时器
  qint64 file_total_size_ = 0;
  qint64 file_sent_size_ = 0;
  bool is_sending_file_ = false;
};
}
#endif // SERIAL_H
