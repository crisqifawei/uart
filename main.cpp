#include "uart_interaction.h"
#include <QApplication>
#include <QFontDatabase>
#include <QTranslator>
#include <QtWidgets>

int main(int argc, char *argv[])
{
  QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
  QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
  QGuiApplication::setHighDpiScaleFactorRoundingPolicy(
      Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
#endif
  QApplication a(argc, argv);
  QApplication::setStyle("Fusion");
  a.setFont(QFontDatabase::systemFont(QFontDatabase::GeneralFont));
  a.setWindowIcon(QIcon(":/logo/logo"));

  QTranslator translator;
  translator.load(QCoreApplication::applicationDirPath() + "/MySerial_zh_CN.qm");
  a.installTranslator(&translator);

  UartNamespace::serial w;
  w.show();

  return a.exec();
}
