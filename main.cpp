#include "uart_interaction.h"
#include <QApplication>
#include <QTranslator>
#include <QtWidgets>

int main(int argc, char *argv[])
{
  QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
  QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
  QApplication a(argc, argv);
  QApplication::setStyle("Fusion");
  a.setFont(QFont("Microsoft YaHei UI", 10));
  a.setWindowIcon(QIcon(":/logo/logo"));

  QTranslator translator;
  translator.load(QCoreApplication::applicationDirPath() + "/MySerial_zh_CN.qm");
  a.installTranslator(&translator);

  UartNamespace::serial w;
  w.show();

  return a.exec();
}
