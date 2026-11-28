#include "waveform_panel.h"
#include <QPainterPath>
#include <QFontDatabase>
#include <QtMath>
#include <QDebug>

static QFont waveformFixedFont(int pointSize, QFont::Weight weight = QFont::Normal)
{
  QFont font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
  font.setPointSize(pointSize);
  font.setWeight(weight);
  return font;
}

// ============================================================
//  WaveformWidget - 逻辑分析仪风格波形绘制
// ============================================================

WaveformWidget::WaveformWidget(QWidget *parent) : QWidget(parent)
{
  setMouseTracking(true);
  setMinimumHeight(160);
  setMinimumWidth(300);
}

void WaveformWidget::addFrame(const UartFrame &frame)
{
  QVector<UartFrame> frames;
  frames.append(frame);
  addFrames(frames);
}

void WaveformWidget::addFrames(const QVector<UartFrame> &frames)
{
  if (frames.isEmpty()) return;

  for (const UartFrame &frame : frames) {
    frames_.append(frame);
    total_cells_ += frame.bit_levels.size() + idle_gap_bits_;
  }

  static const int MAX_WAVEFORM_FRAMES = 10000;
  const int removeCount = qMax(0, frames_.size() - MAX_WAVEFORM_FRAMES);
  for (int i = 0; i < removeCount; ++i) {
    total_cells_ -= frames_[i].bit_levels.size() + idle_gap_bits_;
  }
  if (removeCount > 0) frames_.remove(0, removeCount);

  emit totalWidthChanged(totalWidth());
  update();
}

void WaveformWidget::clearData()
{
  frames_.clear();
  total_cells_ = 0;
  scroll_offset_ = 0;
  emit totalWidthChanged(0);
  update();
}

void WaveformWidget::setPixelsPerBit(int px)
{
  px_per_bit_ = qBound(12, px, 120);
  emit totalWidthChanged(totalWidth());
  update();
}

void WaveformWidget::setScrollOffset(int offset)
{
  scroll_offset_ = offset;
  update();
}

int WaveformWidget::totalWidth() const
{
  return MARGIN_LEFT + total_cells_ * px_per_bit_;
}

void WaveformWidget::paintEvent(QPaintEvent *)
{
  QPainter painter(this);
  painter.setRenderHint(QPainter::Antialiasing);

  // 深色背景
  painter.fillRect(rect(), QColor(0x1a, 0x1a, 0x2e));

  int yHigh = MARGIN_TOP;
  int yLow  = MARGIN_TOP + WAVE_HEIGHT;
  int yAnnotation = yLow + 8;
  int viewWidth = width();

  // 绘制空闲状态的基准线文字
  painter.setFont(waveformFixedFont(8));
  painter.setPen(QColor(100, 110, 130));
  painter.drawText(2, yHigh - 2, "1");
  painter.drawText(2, yLow + 10, "0");

  // 高/低电平虚线参考
  QPen refPen(QColor(50, 55, 70), 1, Qt::DotLine);
  painter.setPen(refPen);
  painter.drawLine(MARGIN_LEFT - scroll_offset_, yHigh, viewWidth, yHigh);
  painter.drawLine(MARGIN_LEFT - scroll_offset_, yLow, viewWidth, yLow);

  if (frames_.isEmpty()) {
    // 绘制空闲线
    QPen idlePen(QColor(0x4f, 0xc3, 0xf7), 2);
    painter.setPen(idlePen);
    painter.drawLine(MARGIN_LEFT, yHigh, viewWidth, yHigh);

    painter.setPen(QColor(120, 130, 150));
    painter.setFont(waveformFixedFont(10));
    painter.drawText(rect(), Qt::AlignCenter,
      QString::fromUtf8("等待串口数据... (UART 逻辑分析仪)"));
    return;
  }

  // 逐帧绘制
  int xPos = MARGIN_LEFT - scroll_offset_;

  for (int fi = 0; fi < frames_.size(); ++fi) {
    const UartFrame &frame = frames_[fi];
    int frameBits = frame.bit_levels.size();
    int frameWidth = frameBits * px_per_bit_;

    // 跳过视口外的帧（优化绘制）
    if (xPos + frameWidth < 0) {
      xPos += frameWidth + idle_gap_bits_ * px_per_bit_;
      continue;
    }
    if (xPos > viewWidth) break;

    int prevLevel = 1; // 空闲状态是高电平

    for (int bi = 0; bi < frameBits; ++bi) {
      int level = frame.bit_levels[bi];
      QString label = (bi < frame.bit_labels.size()) ? frame.bit_labels[bi] : "";

      // 判断 bit 类型和颜色
      QColor color;
      bool isDataBit = false;

      if (bi == 0) {
        // 起始位
        color = QColor(0xf3, 0x8b, 0xa8); // 粉红
      } else if (bi >= 1 && bi <= frame.data_bits) {
        // 数据位
        color = QColor(0x4f, 0xc3, 0xf7); // 天蓝
        isDataBit = true;
      } else if (frame.parity != 0 && bi == frame.data_bits + 1) {
        // 校验位
        color = QColor(0xff, 0xc1, 0x07); // 黄色
      } else {
        // 停止位
        color = QColor(0x66, 0xbb, 0x6a); // 绿色
      }

      int cellX = xPos + bi * px_per_bit_;
      drawBitCell(painter, cellX, yHigh, yLow, level, prevLevel, label, color, isDataBit);
      prevLevel = level;
    }

    // 帧注解（数据值标注）
    int frameStartX = xPos;
    int frameEndX = xPos + frameWidth;
    drawFrameAnnotation(painter, frameStartX, frameEndX, yAnnotation, frame);

    // 帧间空闲
    int idleStartX = xPos + frameWidth;
    int idleEndX = idleStartX + idle_gap_bits_ * px_per_bit_;
    if (idleStartX < viewWidth && idleEndX > 0) {
      // 空闲高电平线
      QPen idlePen(QColor(0x4f, 0xc3, 0xf7), 2);
      painter.setPen(idlePen);
      // 如果最后一个 bit 是高电平，直接画水平线
      int lastLevel = frame.bit_levels.last();
      int startY = lastLevel ? yHigh : yLow;
      if (startY != yHigh) {
        // 需要先跳到高电平
        painter.drawLine(idleStartX, startY, idleStartX, yHigh);
      }
      painter.drawLine(idleStartX, yHigh, idleEndX, yHigh);
    }

    xPos += frameWidth + idle_gap_bits_ * px_per_bit_;
  }

  // 鼠标十字线
  if (mouse_in_ && rect().contains(mouse_pos_)) {
    QPen crossPen(QColor(255, 255, 255, 60), 1, Qt::DashLine);
    painter.setPen(crossPen);
    painter.drawLine(mouse_pos_.x(), 0, mouse_pos_.x(), height());
  }
}

void WaveformWidget::drawBitCell(QPainter &painter, int x, int yHigh, int yLow,
                                  int level, int prevLevel, const QString &label,
                                  const QColor &color, bool isData)
{
  int y = level ? yHigh : yLow;
  int prevY = prevLevel ? yHigh : yLow;

  QPen wavePen(color, 2);
  painter.setPen(wavePen);

  // 如果电平发生变化，画垂直跳变线
  if (prevY != y) {
    painter.drawLine(x, prevY, x, y);
  }

  // 画水平线（当前 bit 的持续时间）
  painter.drawLine(x, y, x + px_per_bit_, y);

  // bit 标注文字
  if (!label.isEmpty()) {
    painter.setFont(waveformFixedFont(8));

    // 标注颜色
    QColor textColor = color.lighter(140);
    painter.setPen(textColor);

    // 文字位置：在 bit 格子中间
    int textY;
    if (isData) {
      // 数据位：标注在波形内侧
      textY = (yHigh + yLow) / 2 + 4;
    } else {
      // 起始位/停止位/校验位：标注在波形外侧上方
      textY = yHigh - 4;
    }

    QRect textRect(x, textY - 8, px_per_bit_, 16);
    painter.drawText(textRect, Qt::AlignCenter, label);
  }
}

void WaveformWidget::drawFrameAnnotation(QPainter &painter, int xStart, int xEnd,
                                          int yAnnotation, const UartFrame &frame)
{
  Q_UNUSED(xEnd);
  // 数据区域的范围（跳过起始位）
  int dataStartX = xStart + px_per_bit_;  // 跳过起始位
  int dataEndX = dataStartX + frame.data_bits * px_per_bit_;

  // 绘制注解背景框
  QRect annoRect(dataStartX, yAnnotation, dataEndX - dataStartX, ANNOTATION_HEIGHT);
  painter.setPen(Qt::NoPen);
  painter.setBrush(QColor(0x31, 0x32, 0x44, 200));
  painter.drawRoundedRect(annoRect, 3, 3);

  // 绘制数据值文本
  QString hexStr = QString("0x%1").arg(frame.data, 2, 16, QChar('0')).toUpper();
  QString decStr = QString::number(frame.data);
  QString charStr;
  if (frame.data >= 0x20 && frame.data <= 0x7E) {
    charStr = QString(" '%1'").arg(QChar(frame.data));
  }
  QString annotation = QString("%1 (%2)%3").arg(hexStr).arg(decStr).arg(charStr);

  painter.setFont(waveformFixedFont(9, QFont::Bold));
  painter.setPen(QColor(0xcd, 0xd6, 0xf4));
  painter.drawText(annoRect, Qt::AlignCenter, annotation);

  // 左右小三角指示
  painter.setPen(QColor(0x58, 0x5b, 0x70));
  painter.drawLine(dataStartX, yAnnotation, dataStartX, yAnnotation + ANNOTATION_HEIGHT);
  painter.drawLine(dataEndX, yAnnotation, dataEndX, yAnnotation + ANNOTATION_HEIGHT);
}

void WaveformWidget::drawIdleLine(QPainter &painter, int x1, int x2, int yHigh)
{
  QPen idlePen(QColor(0x4f, 0xc3, 0xf7), 2);
  painter.setPen(idlePen);
  painter.drawLine(x1, yHigh, x2, yHigh);
}

void WaveformWidget::mouseMoveEvent(QMouseEvent *event)
{
  mouse_pos_ = event->pos();
  mouse_in_ = true;
  update();
  QWidget::mouseMoveEvent(event);
}

void WaveformWidget::wheelEvent(QWheelEvent *event)
{
  // 滚轮缩放
  if (event->modifiers() & Qt::ControlModifier) {
    int delta = event->angleDelta().y() > 0 ? 4 : -4;
    setPixelsPerBit(px_per_bit_ + delta);
    event->accept();
  } else {
    QWidget::wheelEvent(event);
  }
}

void WaveformWidget::leaveEvent(QEvent *event)
{
  mouse_in_ = false;
  update();
  QWidget::leaveEvent(event);
}

// ============================================================
//  WaveformPanel - 逻辑分析仪面板
// ============================================================

WaveformPanel::WaveformPanel(QWidget *parent) : QWidget(parent)
{
  initUI();
}

WaveformPanel::~WaveformPanel()
{
}

void WaveformPanel::initUI()
{
  QVBoxLayout *mainLayout = new QVBoxLayout(this);
  mainLayout->setContentsMargins(4, 4, 4, 4);
  mainLayout->setSpacing(4);

  QString labelStyle = "QLabel { color: #cdd6f4; font-size: 9pt; font-weight: bold; }";
  QString comboStyle =
    "QComboBox { background-color: #313244; color: #cdd6f4; border: 1px solid #45475a; "
    "border-radius: 3px; padding: 2px 6px; font-size: 9pt; }"
    "QComboBox::drop-down { border: none; }"
    "QComboBox QAbstractItemView { background-color: #313244; color: #cdd6f4; "
    "selection-background-color: #585b70; }";
  QString btnStyle =
    "QPushButton { background-color: #45475a; color: #cdd6f4; border: 1px solid #585b70; "
    "border-radius: 3px; padding: 3px 8px; font-weight: bold; font-size: 9pt; }"
    "QPushButton:hover { background-color: #585b70; }"
    "QPushButton:checked { background-color: #f38ba8; color: #1e1e2e; border: 1px solid #f38ba8; }";

  // ---------- 控制栏 ----------
  QHBoxLayout *ctrlRow = new QHBoxLayout;
  ctrlRow->setSpacing(6);

  // UART 参数：数据位
  QLabel *dbLabel = new QLabel(QString::fromUtf8("数据位:"));
  dbLabel->setStyleSheet(labelStyle);
  data_bits_combo_ = new QComboBox;
  data_bits_combo_->addItems({"5", "6", "7", "8"});
  data_bits_combo_->setCurrentIndex(3); // 默认 8
  data_bits_combo_->setFixedWidth(50);
  data_bits_combo_->setStyleSheet(comboStyle);
  connect(data_bits_combo_, static_cast<void(QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
    [this](int idx) { data_bits_ = 5 + idx; });

  // 校验位
  QLabel *parLabel = new QLabel(QString::fromUtf8("校验:"));
  parLabel->setStyleSheet(labelStyle);
  parity_combo_ = new QComboBox;
  parity_combo_->addItems({"None", "Even", "Odd", "Space", "Mark"});
  parity_combo_->setCurrentIndex(0);
  parity_combo_->setFixedWidth(65);
  parity_combo_->setStyleSheet(comboStyle);
  connect(parity_combo_, static_cast<void(QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
    [this](int idx) {
      switch (idx) {
        case 0: parity_ = 0; break;
        case 1: parity_ = 2; break;
        case 2: parity_ = 3; break;
        case 3: parity_ = 4; break;
        case 4: parity_ = 5; break;
      }
    });

  // 停止位
  QLabel *stLabel = new QLabel(QString::fromUtf8("停止位:"));
  stLabel->setStyleSheet(labelStyle);
  stop_bits_combo_ = new QComboBox;
  stop_bits_combo_->addItems({"1", "1.5", "2"});
  stop_bits_combo_->setCurrentIndex(0);
  stop_bits_combo_->setFixedWidth(45);
  stop_bits_combo_->setStyleSheet(comboStyle);
  connect(stop_bits_combo_, static_cast<void(QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
    [this](int idx) { stop_bits_ = idx == 0 ? 1 : (idx == 1 ? 3 : 2); });

  // 帧计数
  frame_count_label_ = new QLabel(QString::fromUtf8("帧: 0"));
  frame_count_label_->setStyleSheet("QLabel { color: #a6adc8; font-size: 9pt; }");
  frame_count_label_->setMinimumWidth(60);

  // 缩放按钮
  zoom_in_button_ = new QPushButton("+");
  zoom_in_button_->setFixedWidth(30);
  zoom_in_button_->setStyleSheet(btnStyle);
  zoom_in_button_->setToolTip(QString::fromUtf8("放大 (Ctrl+滚轮)"));
  connect(zoom_in_button_, &QPushButton::clicked, this, &WaveformPanel::onZoomInClicked);

  zoom_out_button_ = new QPushButton("-");
  zoom_out_button_->setFixedWidth(30);
  zoom_out_button_->setStyleSheet(btnStyle);
  zoom_out_button_->setToolTip(QString::fromUtf8("缩小 (Ctrl+滚轮)"));
  connect(zoom_out_button_, &QPushButton::clicked, this, &WaveformPanel::onZoomOutClicked);

  // 暂停 / 清除
  pause_button_ = new QPushButton(QString::fromUtf8("暂停"));
  pause_button_->setCheckable(true);
  pause_button_->setFixedWidth(60);
  pause_button_->setStyleSheet(btnStyle);
  connect(pause_button_, SIGNAL(toggled(bool)), this, SLOT(onPauseToggled(bool)));

  clear_button_ = new QPushButton(QString::fromUtf8("清除"));
  clear_button_->setFixedWidth(60);
  clear_button_->setStyleSheet(btnStyle);
  connect(clear_button_, SIGNAL(clicked()), this, SLOT(onClearClicked()));

  // 图例
  QLabel *legendLabel = new QLabel;
  legendLabel->setText(
    QString("<span style='color:#f38ba8;'>■</span> %1 "
            "<span style='color:#4fc3f7;'>■</span> %2 "
            "<span style='color:#ffc107;'>■</span> %3 "
            "<span style='color:#66bb6a;'>■</span> %4")
      .arg(QString::fromUtf8("起始位"))
      .arg(QString::fromUtf8("数据位"))
      .arg(QString::fromUtf8("校验位"))
      .arg(QString::fromUtf8("停止位")));
  legendLabel->setStyleSheet("QLabel { color: #a6adc8; font-size: 8pt; }");

  ctrlRow->addWidget(dbLabel);
  ctrlRow->addWidget(data_bits_combo_);
  ctrlRow->addSpacing(6);
  ctrlRow->addWidget(parLabel);
  ctrlRow->addWidget(parity_combo_);
  ctrlRow->addSpacing(6);
  ctrlRow->addWidget(stLabel);
  ctrlRow->addWidget(stop_bits_combo_);
  ctrlRow->addSpacing(12);
  ctrlRow->addWidget(legendLabel);
  ctrlRow->addStretch();
  ctrlRow->addWidget(frame_count_label_);
  ctrlRow->addSpacing(8);
  ctrlRow->addWidget(zoom_out_button_);
  ctrlRow->addWidget(zoom_in_button_);
  ctrlRow->addSpacing(8);
  ctrlRow->addWidget(pause_button_);
  ctrlRow->addWidget(clear_button_);

  mainLayout->addLayout(ctrlRow);

  // ---------- 波形绘制区 ----------
  waveform_widget_ = new WaveformWidget(this);
  mainLayout->addWidget(waveform_widget_, 1);

  // ---------- 水平滚动条 ----------
  h_scrollbar_ = new QScrollBar(Qt::Horizontal, this);
  h_scrollbar_->setRange(0, 0);
  h_scrollbar_->setStyleSheet(
    "QScrollBar:horizontal { background: #181825; height: 12px; border: none; }"
    "QScrollBar::handle:horizontal { background: #45475a; border-radius: 4px; min-width: 30px; }"
    "QScrollBar::handle:horizontal:hover { background: #585b70; }"
    "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }"
  );
  connect(h_scrollbar_, &QScrollBar::valueChanged, waveform_widget_, &WaveformWidget::setScrollOffset);
  mainLayout->addWidget(h_scrollbar_);

  connect(waveform_widget_, &WaveformWidget::totalWidthChanged,
          this, &WaveformPanel::onTotalWidthChanged);

  setLayout(mainLayout);
  setStyleSheet("WaveformPanel { background-color: #1e1e2e; }");
}

void WaveformPanel::setSerialFormat(int dataBits, int parity, int stopBits)
{
  data_bits_ = qBound(5, dataBits, 8);
  parity_ = parity;
  stop_bits_ = stopBits;
  data_bits_combo_->setCurrentText(QString::number(data_bits_));
  switch (parity_) {
    case 2: parity_combo_->setCurrentText("Even"); break;
    case 3: parity_combo_->setCurrentText("Odd"); break;
    case 4: parity_combo_->setCurrentText("Space"); break;
    case 5: parity_combo_->setCurrentText("Mark"); break;
    default: parity_combo_->setCurrentText("None"); break;
  }
  stop_bits_combo_->setCurrentText(stop_bits_ == 3 ? "1.5" : QString::number(stop_bits_));
}

UartFrame WaveformPanel::decodeByteToFrame(unsigned char byte)
{
  UartFrame frame;
  frame.data = byte;
  frame.data_bits = data_bits_;
  frame.parity = parity_;
  frame.stop_bits = stop_bits_;

  // 起始位：低电平
  frame.bit_levels.append(0);
  frame.bit_labels.append("S");

  // 数据位：LSB first
  int onesCount = 0;
  for (int i = 0; i < data_bits_; ++i) {
    int bit = (byte >> i) & 1;
    frame.bit_levels.append(bit);
    frame.bit_labels.append(QString("D%1").arg(i));
    if (bit) onesCount++;
  }

  // 校验位
  if (parity_ == 2) {
    // Even parity: 使数据位+校验位中1的个数为偶数
    int parityBit = (onesCount % 2 == 0) ? 0 : 1;
    frame.bit_levels.append(parityBit);
    frame.bit_labels.append("P");
  } else if (parity_ == 3) {
    // Odd parity: 使数据位+校验位中1的个数为奇数
    int parityBit = (onesCount % 2 == 1) ? 0 : 1;
    frame.bit_levels.append(parityBit);
    frame.bit_labels.append("P");
  } else if (parity_ == 4 || parity_ == 5) {
    frame.bit_levels.append(parity_ == 5 ? 1 : 0);
    frame.bit_labels.append(parity_ == 5 ? "M" : "Sp");
  }

  // 停止位：1.5 停止位用第二个半位标签表示。
  const int stopCells = stop_bits_ == 3 ? 2 : stop_bits_;
  for (int i = 0; i < stopCells; ++i) {
    frame.bit_levels.append(1);
    frame.bit_labels.append(i == 0 ? "T" : (stop_bits_ == 3 ? "T½" : "T2"));
  }

  return frame;
}

void WaveformPanel::feedRawData(const QByteArray &data)
{
  if (data.isEmpty() || paused_) return;

  static const int MAX_WAVEFORM_FRAMES = 10000;
  const int firstByte = qMax(0, data.size() - MAX_WAVEFORM_FRAMES);
  QVector<UartFrame> frames;
  frames.reserve(data.size() - firstByte);
  for (int i = firstByte; i < data.size(); ++i) {
    frames.append(decodeByteToFrame(static_cast<unsigned char>(data[i])));
  }
  waveform_widget_->addFrames(frames);

  frame_count_label_->setText(QString::fromUtf8("帧: %1").arg(waveform_widget_->frameCount()));

  // 自动滚动到最新
  if (auto_scroll_) {
    onScrollToEnd();
  }
}

void WaveformPanel::onClearClicked()
{
  waveform_widget_->clearData();
  frame_count_label_->setText(QString::fromUtf8("帧: 0"));
  h_scrollbar_->setRange(0, 0);
}

void WaveformPanel::onPauseToggled(bool checked)
{
  paused_ = checked;
  auto_scroll_ = !checked;
  pause_button_->setText(checked ? QString::fromUtf8("继续") : QString::fromUtf8("暂停"));
}

void WaveformPanel::onZoomInClicked()
{
  waveform_widget_->setPixelsPerBit(waveform_widget_->pixelsPerBit() + 8);
}

void WaveformPanel::onZoomOutClicked()
{
  waveform_widget_->setPixelsPerBit(waveform_widget_->pixelsPerBit() - 8);
}

void WaveformPanel::onScrollToEnd()
{
  int total = waveform_widget_->totalWidth();
  int viewW = waveform_widget_->width();
  int maxScroll = qMax(0, total - viewW);
  h_scrollbar_->setValue(maxScroll);
}

void WaveformPanel::onTotalWidthChanged(int totalWidth)
{
  int viewW = waveform_widget_->width();
  int maxScroll = qMax(0, totalWidth - viewW);
  h_scrollbar_->setRange(0, maxScroll);
  h_scrollbar_->setPageStep(viewW);

  if (auto_scroll_) {
    h_scrollbar_->setValue(maxScroll);
  }
}
