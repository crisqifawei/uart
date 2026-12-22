#ifndef SERIAL_H
#define SERIAL_H

#include <QMainWindow>
#include <QDockWidget>
#include <QTimer>
#include <QFile>
#include <QFileDialog>
#include <QProgressBar>
#include <QSettings>
#include <QElapsedTimer>
#include <QTextCodec>
#include "uart_core.h"
#include "qserialport.h"
#include "custom_send_panel.h"
#include "waveform_panel.h"

class QScreen;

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
  #define APP_VERSION "V1.0.4"

public:
  explicit serial(QWidget *parent = 0);
  ~serial();

protected:
  bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
  void on_refreshButton_clicked();
  void on_openPortButton_clicked();
  void on_sendButton_clicked();
  void ReadUartData();
  void on_clearTextButton_clicked();
  void on_saveDataButton_clicked();
  void on_actionExit_triggered();
  void on_actionPreferences_triggered();
  void on_actionShowTimestamp_triggered();
  void on_actionAboutInfo_triggered();
  void on_actionCustomSend_triggered();
  void on_customSendButton_clicked();
  void onCustomSendData(const QByteArray &data);
  void on_portComboBox_activated(const QString &arg1);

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
  void setupFunctionalConnections();
  void setSerialUiOpen(bool open);
  void updateLineSignals();
  void handleSerialError(int error, const QString &message);
  void attemptAutomaticOpen();
  void saveFavoriteSettings();
  void restoreFavoriteSettings();
  void updateTimestampMode();
  void updateTerminalModeUi();
  void updateReceiveLogUi();
  void openReceiveLogDirectory();
  void refreshPortList(const QString &preferredPortName = QString());
  QString selectedPortName();
  void fitWindowToAvailableScreen(QScreen *screen = nullptr);
  QByteArray filterTerminalControlSequences(const QByteArray &data);
  void displayTerminalData(const QByteArray &data);
  bool sendTerminalBytes(const QByteArray &data, const QString &localEcho = QString());
  QByteArray lineEndingBytes() const;
  QByteArray applySendScript(const QByteArray &data) const;
  bool sendPayload(const QByteArray &data, bool applyScript, bool appendLineEnding, bool remember = true, bool echo = true);
  void echoSentData(const QByteArray &data, const QString &prefix = QString::fromUtf8("TX"));
  void updateCounterDisplay();
  void sendVisibleTerminalInput();
  void finishFileSend(const QString &status, bool completed = false);

private:
  Ui::serial *ui;
  Uartcore *uart_core_;
  QLabel* rx_display_;
  QLabel* tx_display_;
  QLabel* connect_display_;
  QLabel* serial_info_display_;
  qint64 rx_quantity_ = 0;
  qint64 tx_quantity_ = 0;
  qint64 rx_frame_count_ = 0;
  bool is_the_serial_port_open_ = false;
  bool show_timestamp_ = true;
  QDockWidget *custom_send_dock_;
  CustomSendPanel *custom_send_panel_;
  QDockWidget *waveform_dock_;
  WaveformPanel *waveform_panel_;
  QByteArray recv_buffer_;       // 接收数据聚合缓冲
  QElapsedTimer receive_frame_timer_;
  QElapsedTimer display_flush_timer_;  // 限制最长显示延迟
  QTimer *display_timer_;        // 显示定时器，聚合碎片数据
  QTimer *auto_send_timer_;      // 定时自动发送定时器
  QTimer *serial_monitor_timer_;
  QTimer *reconnect_timer_;
  QSettings settings_;
  QString timestamp_format_ = "yyyy-MM-dd hh:mm:ss";
  QString terminal_line_ending_ = "CRLF";
  QString last_port_name_;
  QString last_port_display_;
  QString terminal_input_text_;
  QByteArray terminal_escape_buffer_;
  QTextDecoder *terminal_decoder_ = nullptr;
  bool terminal_overwrite_mode_ = false;
  bool terminal_line_start_ = true;   // 下一个可见字符是否位于新行首，需要插入时间戳
  int terminal_prefix_len_ = 0;       // 当前行时间戳前缀长度，退格和覆盖时需要跳过
  QByteArray last_sent_data_;
  QByteArray received_history_;
  bool manual_closing_ = false;
  bool reconnect_pending_ = false;
  bool auto_open_pending_ = false;
  bool automatic_open_attempt_ = false;
  int missing_port_polls_ = 0;
  bool dtr_state_ = false;
  bool rts_state_ = false;
  // 文件发送相关
  QFile *send_file_ = nullptr;
  QTimer *file_send_timer_;      // 文件分包发送定时器
  qint64 file_total_size_ = 0;
  qint64 file_sent_size_ = 0;
  bool is_sending_file_ = false;
};
}
#endif // SERIAL_H
