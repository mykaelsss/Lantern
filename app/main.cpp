#include "main-window.h"
#include <QApplication>
#include <QByteArray>
#include <QFile>
#include <QFont>
#include <QString>

int main(int argc, char **argv) {
  QApplication app(argc, argv);

  QFont font{app.font()};
  font.setPointSize(16);
  app.setFont(font);

  QFile style_file(":/style.qss");
  if (!style_file.open(QIODevice::ReadOnly)) {
    qWarning() << "Failed to open style file";
  } else {
    QByteArray style_bytes{style_file.readAll()};
    QString style{QString::fromUtf8(style_bytes)};
    app.setStyleSheet(style);
  }

  MainWindow mw;
  mw.show();

  return app.exec();
}
