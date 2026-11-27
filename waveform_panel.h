#ifndef WAVEFORM_PANEL_H
#define WAVEFORM_PANEL_H

#include <QWidget>
#include <QPainter>
#include <QPen>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QComboBox>
#include <QCheckBox>
#include <QSpinBox>
#include <QLabel>
#include <QPushButton>
#include <QScrollBar>
#include <QVector>
#include <QMouseEvent>
#include <QWheelEvent>

// UART 帧解码结构
struct UartFrame {
  unsigned char data;       // 数据字节值
  int data_bits;            // 数据位数 (5~8)
  int parity;               // 0=None, 2=Even, 3=Odd
  int stop_bits;            // 1=1, 2=2, 3=1.5
  // 每个 bit 的电平序列：Start + Data + [Parity] + Stop
  QVector<int> bit_levels;  // 0=低电平, 1=高电平
  QStringList bit_labels;   // 每个 bit 的标注文字
};

// 逻辑分析仪风格波形绘制区域
class WaveformWidget : public QWidget
{
  Q_OBJECT

public:
  explicit WaveformWidget(QWidget *parent = nullptr);

  void addFrame(const UartFrame &frame);
  void addFrames(const QVector<UartFrame> &frames);
  void clearData();
  void setPixelsPerBit(int px);
  int pixelsPerBit() const { return px_per_bit_; }
  void setScrollOffset(int offset);
  int totalWidth() const;
  int frameCount() const { return frames_.size(); }

signals:
  void totalWidthChanged(int totalWidth);

protected:
  void paintEvent(QPaintEvent *event) override;
  void mouseMoveEvent(QMouseEvent *event) override;
  void wheelEvent(QWheelEvent *event) override;
  void leaveEvent(QEvent *event) override;

private:
  void drawIdleLine(QPainter &painter, int x1, int x2, int yHigh);
  void drawBitCell(QPainter &painter, int x, int yHigh, int yLow,
                   int level, int prevLevel, const QString &label,
                   const QColor &color, bool isData);
  void drawFrameAnnotation(QPainter &painter, int xStart, int xEnd,
                           int yAnnotation, const UartFrame &frame);

  QVector<UartFrame> frames_;
  int total_cells_ = 0;
  int px_per_bit_ = 40;      // 每个 bit 的像素宽度
  int scroll_offset_ = 0;    // 水平滚动偏移
  int idle_gap_bits_ = 2;    // 帧间空闲位数
  QPoint mouse_pos_;
  bool mouse_in_ = false;

  // 绘制常量
  static const int MARGIN_LEFT = 10;
  static const int MARGIN_TOP = 15;
  static const int WAVE_HEIGHT = 60;
  static const int ANNOTATION_HEIGHT = 28;
  static const int FRAME_SPACING = 8;
};

// 波形面板（控制栏 + 波形绘制区 + 滚动条）
class WaveformPanel : public QWidget
{
  Q_OBJECT

public:
  explicit WaveformPanel(QWidget *parent = nullptr);
  ~WaveformPanel();

  // 外部喂入原始串口数据（保持接口不变）
  void feedRawData(const QByteArray &data);
  void setSerialFormat(int dataBits, int parity, int stopBits);

public slots:
  void onClearClicked();
  void onPauseToggled(bool checked);
  void onZoomInClicked();
  void onZoomOutClicked();
  void onScrollToEnd();
  void onTotalWidthChanged(int totalWidth);

private:
  void initUI();
  UartFrame decodeByteToFrame(unsigned char byte);

  WaveformWidget *waveform_widget_;
  QScrollBar *h_scrollbar_;
  QComboBox *data_bits_combo_;
  QComboBox *parity_combo_;
  QComboBox *stop_bits_combo_;
  QPushButton *pause_button_;
  QPushButton *clear_button_;
  QPushButton *zoom_in_button_;
  QPushButton *zoom_out_button_;
  QLabel *frame_count_label_;

  int data_bits_ = 8;    // 5~8
  int parity_ = 0;       // 0=None, 2=Even, 3=Odd
  int stop_bits_ = 1;    // 1=1, 2=2
  bool paused_ = false;
  bool auto_scroll_ = true;
};

#endif // WAVEFORM_PANEL_H
