#include "custom_send_panel.h"
#include <QDebug>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QRegularExpression>
#include <QSizePolicy>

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
  setObjectName("customSendPanel");
  setStyleSheet(QString::fromUtf8(R"QSS(
    #customSendPanel { background: #1d2430; }
    QCheckBox, QSpinBox, QPushButton { font-size: 9pt; }
    QSpinBox {
      min-height: 24px; background: #2c3340; color: #e0e2e6;
      border: 1px solid #3a4453; border-radius: 3px; padding: 0 4px;
    }
    QPushButton { min-height: 24px; padding: 0 6px; }
    QTableWidget {
      background: #1f2632; alternate-background-color: #242c39;
      color: #dce1e8; gridline-color: #34404f;
      border: 1px solid #34404f; border-radius: 4px;
      font-size: 9pt; selection-background-color: #1678b8;
    }
    QHeaderView::section {
      background: #2a3341; color: #e6eaf0; padding: 4px 2px;
      border: 0; border-right: 1px solid #3a4555;
      border-bottom: 1px solid #3a4555; font-weight: bold;
    }
    QHeaderView::section:vertical { color: #aeb8c6; font-weight: normal; }
    QPlainTextEdit {
      background: #2c3340; color: #e0e2e6;
      border: 1px solid #3b4554; border-radius: 3px;
      padding: 2px 4px; font-size: 9pt;
      selection-background-color: #1678b8;
    }
    QPlainTextEdit:hover { border-color: #536071; }
    QPlainTextEdit:focus { border-color: #45c7fa; }
    QLineEdit {
      background: #252d39; color: #dce1e8;
      border: 1px solid #35404e; border-radius: 3px;
      padding: 2px 5px; font-size: 9pt;
    }
    QLineEdit:hover { border-color: #536071; }
    QLineEdit:focus { border-color: #45c7fa; }
  )QSS"));

  QVBoxLayout *mainLayout = new QVBoxLayout(this);
  mainLayout->setContentsMargins(4, 4, 4, 4);
  mainLayout->setSpacing(5);

  // 顶部操作栏
  QHBoxLayout *topLayout = new QHBoxLayout;
  topLayout->setContentsMargins(0, 0, 0, 0);
  topLayout->setSpacing(4);

  loopCheckBox_ = new QCheckBox(QString::fromUtf8("循环发送"));
  loopIntervalSpin_ = new QSpinBox;
  loopIntervalSpin_->setRange(50, 60000);
  loopIntervalSpin_->setValue(1000);
  loopIntervalSpin_->setSuffix(" ms");
  loopIntervalSpin_->setFixedWidth(82);

  autoWrapCheckBox_ = new QCheckBox(QString::fromUtf8("自动换行"));
  autoWrapCheckBox_->setToolTip(
      QString::fromUtf8("长内容在“发送内容”列中自动换行显示"));

  topLayout->addWidget(loopCheckBox_);
  topLayout->addWidget(loopIntervalSpin_);
  topLayout->addWidget(autoWrapCheckBox_);
  topLayout->addStretch();
  saveButton_ = new QPushButton(QString::fromUtf8("保存"));
  loadButton_ = new QPushButton(QString::fromUtf8("加载"));
  saveButton_->setFixedWidth(42);
  loadButton_->setFixedWidth(42);
  topLayout->addWidget(saveButton_);
  topLayout->addWidget(loadButton_);
  mainLayout->addLayout(topLayout);

  connect(saveButton_, &QPushButton::clicked, this, &CustomSendPanel::onSaveClicked);
  connect(loadButton_, &QPushButton::clicked, this, &CustomSendPanel::onLoadClicked);
  connect(loopCheckBox_, &QCheckBox::toggled, this, &CustomSendPanel::onLoopToggled);
  connect(autoWrapCheckBox_, &QCheckBox::toggled,
          this, &CustomSendPanel::onAutoWrapToggled);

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
  table_->verticalHeader()->setFixedWidth(34);
  table_->verticalHeader()->setDefaultSectionSize(30);
  table_->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);

  // 列宽设置：HEX 和操作固定，发送内容占大比例，注释适当加宽
  table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
  table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
  table_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Interactive);
  table_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Fixed);

  table_->setColumnWidth(0, 44);
  table_->setColumnWidth(2, 130);
  table_->setColumnWidth(3, 66);

  QFont headerFont = table_->horizontalHeader()->font();
  headerFont.setPointSize(9);
  headerFont.setBold(true);
  table_->horizontalHeader()->setFont(headerFont);

  table_->setAlternatingRowColors(true);
  table_->setSelectionMode(QAbstractItemView::NoSelection);
  table_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
  // 固定滚动条占位，避免切换换行时因滚动条显隐导致 Stretch 列宽变化
  table_->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
  table_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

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

    // 发送内容：使用多行控件，通过顶部“自动换行”选项切换换行模式
    QPlainTextEdit *contentEdit = new QPlainTextEdit;
    contentEdit->setObjectName(QString("contentEdit_%1").arg(row));
    contentEdit->setLineWrapMode(QPlainTextEdit::NoWrap);
    contentEdit->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    contentEdit->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    contentEdit->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    contentEdit->setTabChangesFocus(true);
    table_->setCellWidget(row, 1, contentEdit);

    // 注释
    QLineEdit *commentEdit = new QLineEdit;
    commentEdit->setObjectName(QString("commentEdit_%1").arg(row));
    commentEdit->setPlaceholderText(QString::fromUtf8("备注"));
    table_->setCellWidget(row, 2, commentEdit);

    // 发送按钮
    QPushButton *sendBtn = new QPushButton(QString::fromUtf8("发送"));
    sendBtn->setObjectName(QString("sendBtn_%1").arg(row));
    sendBtn->setStyleSheet(
      "QPushButton { min-height: 22px; padding: 0; background: #147cb9; color: white; "
      "border: 1px solid #147cb9; border-radius: 3px; font-weight: bold; }"
      "QPushButton:hover { background: #1a90cf; }"
      "QPushButton:pressed { background: #0f6899; }");
    connect(sendBtn, &QPushButton::clicked, [this, row]() {
      onSendButtonClicked(row);
    });
    table_->setCellWidget(row, 3, sendBtn);
  }

  mainLayout->addWidget(table_, 1);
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

QPlainTextEdit *CustomSendPanel::contentEditor(int row) const
{
  return qobject_cast<QPlainTextEdit*>(table_->cellWidget(row, 1));
}

QByteArray CustomSendPanel::getRowData(int row)
{
  QCheckBox *hexCheck = table_->cellWidget(row, 0)->findChild<QCheckBox*>();
  QPlainTextEdit *contentEdit = contentEditor(row);
  if (!contentEdit) {
    return QByteArray();
  }

  QString content = contentEdit->toPlainText();
  if (content.isEmpty()) {
    return QByteArray();
  }

  if (hexCheck && hexCheck->isChecked()) {
    return hexStringToByteArray(content);
  }
  return content.toLocal8Bit();
}

void CustomSendPanel::onAutoWrapToggled(bool checked)
{
  for (int row = 0; row < CUSTOM_SEND_ROW_COUNT; row++) {
    QPlainTextEdit *editor = contentEditor(row);
    if (editor) {
      editor->setLineWrapMode(checked ? QPlainTextEdit::WidgetWidth
                                      : QPlainTextEdit::NoWrap);
      editor->setHorizontalScrollBarPolicy(checked ? Qt::ScrollBarAlwaysOff
                                                   : Qt::ScrollBarAsNeeded);
    }
    table_->setRowHeight(row, checked ? 52 : 30);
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
    QPlainTextEdit *contentEdit = contentEditor(row);
    QLineEdit *commentEdit = qobject_cast<QLineEdit*>(table_->cellWidget(row, 2));

    QJsonObject obj;
    obj["hex"] = hexCheck ? hexCheck->isChecked() : false;
    obj["content"] = contentEdit ? contentEdit->toPlainText() : "";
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
    QPlainTextEdit *contentEdit = contentEditor(row);
    QLineEdit *commentEdit = qobject_cast<QLineEdit*>(table_->cellWidget(row, 2));

    if (hexCheck) hexCheck->setChecked(obj["hex"].toBool());
    if (contentEdit) contentEdit->setPlainText(obj["content"].toString());
    if (commentEdit) commentEdit->setText(obj["comment"].toString());
  }
}
