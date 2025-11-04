#include "longpollworker.h"

LongPollWorker::LongPollWorker(TgBot::Bot &bot, QObject *parent) : m_bot(bot)
{
}

void LongPollWorker::startLongPoll()
{
    try {
        TgBot::TgLongPoll longPoll(m_bot);
//        qDebug() << "Long poll started in thread: " << QThread::currentThread();
        while (!m_stop) longPoll.start();
    }  catch (TgBot::TgException &e) {
        emit signalError(QString::fromStdString(e.what()));
    }
}

void LongPollWorker::stopLongPoll()
{
    m_stop = true;
}
