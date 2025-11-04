#ifndef RANDOMBOT_H
#define RANDOMBOT_H

#include <QObject>
#include <tgbot/tgbot.h>

class RandomGenerator;
class LongPollWorker;

class RandomBot : public QObject
{
    Q_OBJECT
public:
    RandomBot(const std::string &botToken, QObject *parent = nullptr);
    ~RandomBot();

public slots:
    void slotRandomNum(int num);
    void slotLongPollError(const QString &error);

private:
    void setupCommands();
    void start();

private:
    TgBot::Bot m_bot;
    RandomGenerator* m_randomGenerator;
    QThread* m_randomGeneratorThread;
    LongPollWorker* m_longPollWorker;
    QThread* m_longPollWorkerThread;
};

#endif // RANDOMBOT_H
