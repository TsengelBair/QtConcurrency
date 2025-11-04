#ifndef LONGPOLLWORKER_H
#define LONGPOLLWORKER_H

#include <QObject>
#include <tgbot/tgbot.h>

class LongPollWorker : public QObject
{
    Q_OBJECT
public:
    explicit LongPollWorker(TgBot::Bot &bot, QObject *parent = nullptr);

    void startLongPoll();
    void stopLongPoll();

signals:
    void signalError(const QString &errMsg);

private:
    TgBot::Bot &m_bot;
    std::atomic<bool> m_stop {false};
};

#endif // LONGPOLLWORKER_H
