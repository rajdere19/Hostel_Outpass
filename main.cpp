#include "mainwindow.h"
#include "datamanager.h"

#include <QApplication>
#include <QFile>
#include <QLocale>
#include <QTranslator>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    QFile styleFile(":/hostelpass/styles.qss");
    if (styleFile.open(QIODevice::ReadOnly | QIODevice::Text))
        a.setStyleSheet(QString::fromUtf8(styleFile.readAll()));

    const QStringList arguments = QCoreApplication::arguments();
    if (arguments.contains("--clear-data")) {
        DataManager data;
        QString error;
        return data.clearAllRecords(error) ? 0 : 1;
    }
    if (arguments.contains("--seed-demo")) {
        DataManager data;
        data.seedDemoData();
        return 0;
    }

    QTranslator translator;
    const QStringList uiLanguages = QLocale::system().uiLanguages();
    for (const QString &locale : uiLanguages) {
        const QString baseName = "Hostel_Outpass_" + QLocale(locale).name();
        if (translator.load(":/i18n/" + baseName)) {
            a.installTranslator(&translator);
            break;
        }
    }
    MainWindow w;
    w.show();
    return QApplication::exec();
}
