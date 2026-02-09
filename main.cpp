#include "uart_interaction.h"
#include <QApplication>
#include <QTranslator>
#include <QtWidgets>
#include <Windows.h>

int main(int argc, char *argv[])
{
  QApplication a(argc, argv);
  QTranslator translator;
  translator.load("./MySerial_zh_CN.qm");
  a.installTranslator(&translator);

  UartNamespace::serial w;
  w.show();

  return a.exec();
}
