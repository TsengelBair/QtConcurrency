#include <QCoreApplication>
#include <QDebug>
#include <QThread>
#include "randombot.h"


int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);

    qDebug() << "=== Main started in thread:" << QThread::currentThread();

    RandomBot bot("your_bot_token");

    return a.exec();
}
