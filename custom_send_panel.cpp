#include "custom_send_panel.h"
#include <QDebug>
#include <QMessageBox>
#include <QRegularExpression>

CustomSendPanel::CustomSendPanel(QWidget *parent) : QWidget(parent),
  loopCurrentRow_(0),
  serialPortOpen_(false)
{
  initUI();
}

CustomSendPanel::~CustomSendPanel()
{
  if (loopTimer_->isActive()) {
    loopTimer_->stop();
  }
}

void CustomSendPanel::setSerialPortOpen(bool open)
{
  serialPortOpen_ = open;
  if (!open && loopTimer_->isActive()) {
    // 串口关闭时自动停止循环发送
    loopCheckBox_->setChecked(false);
  }
}

void CustomSendPanel::stopLoop()
{
  if (loopCheckBox_->isChecked()) {
    loopCheckBox_->setChecked(false);
  }
}

void CustomSendPanel::initUI()
{
  QVBoxLayout *mainLayout = new QVBoxLayout(this);
  mainLayout->setContentsMargins(4, 4, 4, 4);
  mainLayout->setSpacing(4);

  // 顶部操作栏
  QHBoxLayout *topLayout = new QHBoxLayout;
  topLayout->setSpacing(6);

  loopCheckBox_ = new QCheckBox(QString::fromUtf8("循环发送"));
  loopIntervalSpin_ = new QSpinBox;
  loopIntervalSpin_->setRange(50, 60000);
  loopIntervalSpin_->setValue(1000);
  loopIntervalSpin_->setSuffix(" ms");
  loopIntervalSpin_->setFixedWidth(100);

  topLayout->addWidget(loopCheckBox_);
  topLayout->addWidget(loopIntervalSpin_);
  topLayout->addStretch();
  saveButton_ = new QPushButton(QString::fromUtf8("保存"));
  loadButton_ = new QPushButton(QString::fromUtf8("加载"));
  saveButton_->setFixedWidth(50);
  loadButton_->setFixedWidth(50);
  topLayout->addWidget(saveButton_);
  topLayout->addWidget(loadButton_);
  mainLayout->addLayout(topLayout);

  connect(saveButton_, &QPushButton::clicked, this, &CustomSendPanel::onSaveClicked);
  connect(loadButton_, &QPushButton::clicked, this, &CustomSendPanel::onLoadClicked);
  connect(loopCheckBox_, &QCheckBox::toggled, this, &CustomSendPanel::onLoopToggled);

  // 循环定时器
  loopTimer_ = new QTimer(this);
  connect(loopTimer_, &QTimer::timeout, this, &CustomSendPanel::onLoopTimerTimeout);

  // 表格: 列 = HEX, 发送内容, 注释, 发送
  table_ = new QTableWidget(CUSTOM_SEND_ROW_COUNT, 4, this);
  table_->setHorizontalHeaderLabels({
    QString::fromUtf8("HEX"),
    QString::fromUtf8("发送内容"),
    QString::fromUtf8("注释"),
    QString::fromUtf8("操作")
  });

  // 序号列：设置垂直表头显示"序号"标签
  QStringList vHeaders;
  for (int i = 0; i < CUSTOM_SEND_ROW_COUNT; i++) {
    vHeaders << QString::number(i + 1);
  }
  table_->setVerticalHeaderLabels(vHeaders);
  table_->verticalHeader()->setDefaultAlignment(Qt::AlignCenter);
  table_->verticalHeader()->setFixedWidth(30);
  table_->verticalHeader()->setDefaultSectionSize(26);

  // 列宽设置：HEX 固定，发送内容占大比例，注释小一些，操作固定
  table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
  table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
  table_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Interactive);
  table_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Fixed);

  table_->setColumnWidth(0, 36);
  table_->setColumnWidth(2, 80);
  table_->setColumnWidth(3, 40);

  // HEX 表头字体设置小一些，确保完整显示
  QTableWidgetItem *hexHeader = table_->horizontalHeaderItem(0);
  if (hexHeader) {
    QFont headerFont = hexHeader->font();
    headerFont.setPointSize(7);
    hexHeader->setFont(headerFont);
  }

  // 表格样式
  table_->setAlternatingRowColors(true);
  table_->setSelectionMode(QAbstractItemView::NoSelection);
  table_->setStyleSheet(
    "QTableWidget { gridline-color: #d0d0d0; font-size: 9pt; }"
    "QHeaderView::section { background-color: #f0f0f0; padding: 2px; border: 1px solid #d0d0d0; font-size: 9pt; }"
  );

  for (int row = 0; row < CUSTOM_SEND_ROW_COUNT; row++) {
    // HEX 勾选框：居中显示
    QWidget *checkWidget = new QWidget;
    QHBoxLayout *checkLayout = new QHBoxLayout(checkWidget);
    checkLayout->setContentsMargins(0, 0, 0, 0);
    checkLayout->setAlignment(Qt::AlignCenter);
    QCheckBox *hexCheck = new QCheckBox;
    hexCheck->setObjectName(QString("hexCheck_%1").arg(row));
    checkLayout->addWidget(hexCheck);
    table_->setCellWidget(row, 0, checkWidget);

    // 发送内容
    QLineEdit *contentEdit = new QLineEdit;
    contentEdit->setObjectName(QString("contentEdit_%1").arg(row));
    contentEdit->setFrame(false);
    contentEdit->setStyleSheet("QLineEdit { padding: 1px 2px; }");
    table_->setCellWidget(row, 1, contentEdit);

    // 注释
    QLineEdit *commentEdit = new QLineEdit;
    commentEdit->setObjectName(QString("commentEdit_%1").arg(row));
    commentEdit->setFrame(false);
    commentEdit->setPlaceholderText(QString::fromUtf8("备注"));
    commentEdit->setStyleSheet("QLineEdit { padding: 1px 2px; color: #666; }");
    table_->setCellWidget(row, 2, commentEdit);

    // 发送按钮
    QPushButton *sendBtn = new QPushButton(QString::fromUtf8("发送"));
    sendBtn->setObjectName(QString("sendBtn_%1").arg(row));
    sendBtn->setStyleSheet("QPushButton { font-size: 8pt; padding: 1px; }");
    connect(sendBtn, &QPushButton::clicked, [this, row]() {
      onSendButtonClicked(row);
    });
    table_->setCellWidget(row, 3, sendBtn);
  }

  mainLayout->addWidget(table_);
  setLayout(mainLayout);
}

QByteArray CustomSendPanel::hexStringToByteArray(const QString &hexStr)
{
  QString compact = hexStr.trimmed();
  compact.remove(QRegularExpression("0[xX]"));
  compact.remove(QRegularExpression("[\\s,;:_-]"));
  if (compact.isEmpty()) return QByteArray();
  if (compact.size() % 2 != 0 || !QRegularExpression("^[0-9A-Fa-f]+$").match(compact).hasMatch()) {
    QMessageBox::warning(this, QString::fromUtf8("HEX 格式错误"),
                         QString::fromUtf8("请输入字节对，例如 AA 55 或 AA55。"));
    return QByteArray();
  }

  QByteArray data;
  for (int i = 0; i < compact.size(); i += 2) {
    data.append(static_cast<char>(compact.mid(i, 2).toInt(nullptr, 16)));
  }
  return data;
}

QByteArray CustomSendPanel::getRowData(int row)
{
  QCheckBox *hexCheck = table_->cellWidget(row, 0)->findChild<QCheckBox*>();
  QLineEdit *contentEdit = qobject_cast<QLineEdit*>(table_->cellWidget(row, 1));

  if (!contentEdit || contentEdit->text().isEmpty()) {
    return QByteArray();
  }

  QString content = contentEdit->text();
  if (hexCheck && hexCheck->isChecked()) {
    return hexStringToByteArray(content);
  } else {
    return content.toLocal8Bit();
  }
}

void CustomSendPanel::onSendButtonClicked(int row)
{
  QByteArray data = getRowData(row);
  if (data.isEmpty()) {
    return;
  }
  emit sendData(data);
}

void CustomSendPanel::onLoopToggled(bool checked)
{
  if (checked) {
    if (!serialPortOpen_) {
      QMessageBox::warning(this, QString::fromUtf8("提示"),
        QString::fromUtf8("串口未打开，无法启动循环发送"));
      loopCheckBox_->setChecked(false);
      return;
    }
    loopCurrentRow_ = 0;
    loopTimer_->start(loopIntervalSpin_->value());
    loopIntervalSpin_->setEnabled(false);
  } else {
    loopTimer_->stop();
    loopIntervalSpin_->setEnabled(true);
    // 取消所有行的高亮
    for (int row = 0; row < CUSTOM_SEND_ROW_COUNT; row++) {
      if (table_->verticalHeaderItem(row)) {
        table_->verticalHeaderItem(row)->setBackground(QBrush());
      }
    }
  }
}

void CustomSendPanel::onLoopTimerTimeout()
{
  // 从当前行开始查找有数据的行
  int startRow = loopCurrentRow_;
  bool found = false;

  for (int i = 0; i < CUSTOM_SEND_ROW_COUNT; i++) {
    int row = (startRow + i) % CUSTOM_SEND_ROW_COUNT;
    QByteArray data = getRowData(row);
    if (!data.isEmpty()) {
      // 高亮当前发送行
      for (int r = 0; r < CUSTOM_SEND_ROW_COUNT; r++) {
        if (table_->verticalHeaderItem(r)) {
          table_->verticalHeaderItem(r)->setBackground(
            r == row ? QBrush(QColor(0, 200, 0, 80)) : QBrush());
        }
      }

      emit sendData(data);
      loopCurrentRow_ = (row + 1) % CUSTOM_SEND_ROW_COUNT;
      found = true;
      break;
    }
  }

  if (!found) {
    // 没有任何有数据的行，停止循环
    loopCheckBox_->setChecked(false);
  }
}

void CustomSendPanel::onSaveClicked()
{
  QString fileName = QFileDialog::getSaveFileName(this,
    QString::fromUtf8("保存自定义指令"), ".", "JSON (*.json)");
  if (fileName.isEmpty()) return;

  QJsonArray arr;
  for (int row = 0; row < CUSTOM_SEND_ROW_COUNT; row++) {
    QCheckBox *hexCheck = table_->cellWidget(row, 0)->findChild<QCheckBox*>();
    QLineEdit *contentEdit = qobject_cast<QLineEdit*>(table_->cellWidget(row, 1));
    QLineEdit *commentEdit = qobject_cast<QLineEdit*>(table_->cellWidget(row, 2));

    QJsonObject obj;
    obj["hex"] = hexCheck ? hexCheck->isChecked() : false;
    obj["content"] = contentEdit ? contentEdit->text() : "";
    obj["comment"] = commentEdit ? commentEdit->text() : "";
    arr.append(obj);
  }

  QJsonDocument doc(arr);
  QFile file(fileName);
  if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
    file.write(doc.toJson());
    file.close();
  }
}

void CustomSendPanel::onLoadClicked()
{
  QString fileName = QFileDialog::getOpenFileName(this,
    QString::fromUtf8("加载自定义指令"), ".", "JSON (*.json)");
  if (fileName.isEmpty()) return;

  QFile file(fileName);
  if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return;

  QByteArray fileData = file.readAll();
  file.close();

  QJsonDocument doc = QJsonDocument::fromJson(fileData);
  if (!doc.isArray()) return;

  QJsonArray arr = doc.array();
  int count = qMin(arr.size(), CUSTOM_SEND_ROW_COUNT);
  for (int row = 0; row < count; row++) {
    QJsonObject obj = arr[row].toObject();

    QCheckBox *hexCheck = table_->cellWidget(row, 0)->findChild<QCheckBox*>();
    QLineEdit *contentEdit = qobject_cast<QLineEdit*>(table_->cellWidget(row, 1));
    QLineEdit *commentEdit = qobject_cast<QLineEdit*>(table_->cellWidget(row, 2));

    if (hexCheck) hexCheck->setChecked(obj["hex"].toBool());
    if (contentEdit) contentEdit->setText(obj["content"].toString());
    if (commentEdit) commentEdit->setText(obj["comment"].toString());
  }
}
