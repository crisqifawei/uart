#ifndef CUSTOM_SEND_PANEL_H
#define CUSTOM_SEND_PANEL_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QCheckBox>
#include <QLineEdit>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QFile>
#include <QTextStream>
#include <QFileDialog>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QTimer>

#define CUSTOM_SEND_ROW_COUNT 20

class CustomSendPanel : public QWidget
{
  Q_OBJECT

public:
  explicit CustomSendPanel(QWidget *parent = nullptr);
  ~CustomSendPanel();
  void setSerialPortOpen(bool open);
  void stopLoop();

signals:
  void sendData(const QByteArray &data);

private slots:
  void onSendButtonClicked(int row);
  void onSaveClicked();
  void onLoadClicked();
  void onLoopToggled(bool checked);
  void onLoopTimerTimeout();
  void onAutoWrapToggled(bool checked);

private:
  void initUI();
  QByteArray getRowData(int row);
  QByteArray hexStringToByteArray(const QString &hexStr);
  class QPlainTextEdit *contentEditor(int row) const;

  QTableWidget *table_;
  QPushButton *saveButton_;
  QPushButton *loadButton_;
  QCheckBox *loopCheckBox_;
  QCheckBox *autoWrapCheckBox_;
  QSpinBox *loopIntervalSpin_;
  QTimer *loopTimer_;
  int loopCurrentRow_;
  bool serialPortOpen_;
};

#endif // CUSTOM_SEND_PANEL_H
