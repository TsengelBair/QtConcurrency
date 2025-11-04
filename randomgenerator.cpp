#include <QRandomGenerator>
#include <QTimer>
#include <QDebug>
#include <QThread>
#include "randomgenerator.h"

RandomGenerator::RandomGenerator(QObject *parent)
    : QObject{parent}
{
}

void RandomGenerator::generateRandomNum()
{
    qDebug() << "=== RandomGenerator::generateRandomNum() in thread:" << QThread::currentThread();
    QTimer* timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this](){
        int num = QRandomGenerator::global()->bounded(100);
        emit signalRandomNum(num);
    });

    timer->start(1000);
}
