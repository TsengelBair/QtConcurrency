#include <QThread>
#include <QDebug>
#include "randombot.h"
#include "randomgenerator.h"
#include "longpollworker.h"

RandomBot::RandomBot(const std::string &botToken, QObject *parent) : m_bot(botToken)
{
    qDebug() << "=== RandomBot constructor in thread:" << QThread::currentThread();

    m_randomGeneratorThread = new QThread();
    m_randomGenerator = new RandomGenerator();
    m_randomGenerator->moveToThread(m_randomGeneratorThread);

    connect(m_randomGeneratorThread, &QThread::started, m_randomGenerator, &RandomGenerator::generateRandomNum);
    connect(m_randomGenerator, &RandomGenerator::signalRandomNum, this, &RandomBot::slotRandomNum);

    /// удаление объектов при завершении потока
    connect(m_randomGeneratorThread, &QThread::finished, m_randomGenerator, &QObject::deleteLater);
    connect(m_randomGeneratorThread, &QThread::finished, m_randomGeneratorThread, &QThread::deleteLater);

    m_randomGeneratorThread->start();

    setupCommands();
    start();
}

RandomBot::~RandomBot()
{
}

void RandomBot::slotRandomNum(int num)
{
    m_bot.getApi().sendMessage(898098584, std::to_string(num));
}

void RandomBot::slotLongPollError(const QString &error)
{
    m_bot.getApi().sendMessage(898098584, error.toStdString());
}

void RandomBot::setupCommands()
{
    m_bot.getEvents().onCommand("subscribe", [&](TgBot::Message::Ptr message) {
        m_bot.getApi().sendMessage(message->chat->id, "Подписка, для отписки отправьте /reject"
                                   /*+ std::to_string(message->chat->id)*/);
    });

    m_bot.getEvents().onCommand("reject", [&](TgBot::Message::Ptr message) {
        m_bot.getApi().sendMessage(message->chat->id, "Отписка, для подписки отправьте /subscribe"
                                   /*+ std::to_string(message->chat->id)*/);
    });
}

void RandomBot::start()
{
    m_longPollWorkerThread = new QThread();
    m_longPollWorker = new LongPollWorker(m_bot);
    m_longPollWorker->moveToThread(m_longPollWorkerThread);

    connect(m_longPollWorkerThread, &QThread::started, m_longPollWorker, &LongPollWorker::startLongPoll);
    connect(m_longPollWorker, &LongPollWorker::signalError, this, &RandomBot::slotLongPollError);
    connect(m_longPollWorkerThread, &QThread::finished, m_longPollWorker, &QObject::deleteLater);
    connect(m_longPollWorkerThread, &QThread::finished, m_longPollWorkerThread, &QThread::deleteLater);

    m_longPollWorkerThread->start();
}
