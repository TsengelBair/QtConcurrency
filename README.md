## Реализация многопоточности в Qt на примере телеграмм бота

Задача звучит следующим образом: необходимо написать телеграм бота, с интерфейсом добавления/удаления пользователя и при этом генерирующего рандомное число каждую секунду.

Начнем со сборки библиотеки из исходников

1) Переходим в репозиторий: https://github.com/reo7sp/tgbot-cpp
2) Клонируем проект в любую папку: https://github.com/reo7sp/tgbot-cpp.git
3) Переходим в проект и создаем build директорию 
4) Выполняем команду cmake .. && make -j12 (12 - кол-во ядер)
5) sudo make install

### Qt

Создаем консольное qt приложение и указываем в cmake файле все зависимости, необходимые для работы библиотеки


```c++
# зависимости используемые библиотекой
find_package(Boost REQUIRED COMPONENTS system)
find_package(OpenSSL REQUIRED)
find_package(CURL REQUIRED)
find_package(Threads REQUIRED)

# подключение библиотеки
find_library(TG_BOT_LIB TgBot)
if (NOT TG_BOT_LIB)
    message(FATAL_ERROR "TgBot lib not found")
endif()

# указание библиотек линковщику
target_link_libraries(tg_bot_concurrency
    Qt${QT_VERSION_MAJOR}::Core
    ${TG_BOT_LIB}
    Boost::system
    OpenSSL::SSL
    CURL::libcurl
    Threads::Threads
)
```

Создаем класс RandomBot унаследовавшись от QObject, поскольку данный класс будет использовать сигнально слотовые соединения

Для доступа к апи телеграмма необходимо использовать библиотечный класс телеграм бота, поэтому его выносим в private секцию.

```c++
#include <QObject>
#include <tgbot/tgbot.h> /// библиотека для TgBot::Bot

class RandomBot : public QObject
{
    Q_OBJECT
public:
    RandomBot(QObject *parent = nullptr);
    ~RandomBot();

private:
    TgBot::Bot m_bot;
};
```

Для запуска тг бота необходимо параметром в библиотечный объект телеграм бота передать токен, полученный у BotFather

![Bot_father](img/bot_father.png)

```c++
#include <QObject>
#include <tgbot/tgbot.h> 

class RandomBot : public QObject
{
    Q_OBJECT
public:
    RandomBot(const std::string &botToken, QObject *parent = nullptr);
    ~RandomBot();

private:
    TgBot::Bot m_bot;
};
```

В конструкторе выполняем инициализацию бота, переданным токеном и создаем обработчики команд для добавления удаления пользователя (для простоты используем заглушки, а не реальное вз-е с базой данных) после чего выполняем запуск, причем библиотека предоставляет запуск бота через longPoll в бесконечном цикле (к этому вернемся позже)
```c++
#include "randombot.h"

RandomBot::RandomBot(const std::string &botToken, QObject *parent) : m_bot(botToken)
{
    m_bot.getEvents().onCommand("subscribe", [&](TgBot::Message::Ptr message) {
        m_bot.getApi().sendMessage(message->chat->id, "Подписка, для отписки отправьте /reject, chatId: "
                                   + std::to_string(message->chat->id));
    });

    m_bot.getEvents().onCommand("reject", [&](TgBot::Message::Ptr message) {
        m_bot.getApi().sendMessage(message->chat->id, "Отписка, для отписки отправьте /subscribe, chatId: "
                                   + std::to_string(message->chat->id));
    });

    try {
       printf("Bot username: %s\n", m_bot.getApi().getMe()->username.c_str());
       TgBot::TgLongPoll longPoll(m_bot);
       while (true) {
           printf("Long poll started\n");
           longPoll.start();
       }
   } catch (TgBot::TgException& e) {
       printf("error: %s\n", e.what());
    }
}
```

Для будущего удобства вынесем обработку команд и запуск в два отдельных метода

```c++
#include <QObject>
#include <tgbot/tgbot.h>

class RandomBot : public QObject
{
    Q_OBJECT
public:
    RandomBot(const std::string &botToken, QObject *parent = nullptr);
    ~RandomBot();

private:
    void setupCommands();
    void start();

private:
    TgBot::Bot m_bot;
};
```

```c++
#include "randombot.h"

RandomBot::RandomBot(const std::string &botToken, QObject *parent) : m_bot(botToken)
{
    setupCommands();
    start();
}

RandomBot::~RandomBot()
{
}

void RandomBot::setupCommands()
{
    m_bot.getEvents().onCommand("subscribe", [&](TgBot::Message::Ptr message) {
        m_bot.getApi().sendMessage(message->chat->id, "Подписка, для отписки отправьте /reject, chatId: "
                                   + std::to_string(message->chat->id));
    });

    m_bot.getEvents().onCommand("reject", [&](TgBot::Message::Ptr message) {
        m_bot.getApi().sendMessage(message->chat->id, "Отписка, для отписки отправьте /subscribe, chatId: "
                                   + std::to_string(message->chat->id));
    });
}

void RandomBot::start()
{
    try {
       printf("Bot username: %s\n", m_bot.getApi().getMe()->username.c_str());
       TgBot::TgLongPoll longPoll(m_bot);
       while (true) {
           printf("Long poll started\n");
           longPoll.start();
       }
    } catch (TgBot::TgException& e) {
       printf("error: %s\n", e.what());
    }
}
```

Создаем в main.cpp объект бота, передав токен и тестируем

```c++
#include <QCoreApplication>
#include "randombot.h"

int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);

    RandomBot bot("your_token_here");

    return a.exec();
}
```

![Test](./img/test_3.png)


### Генерация рандомного числа

Создаем класс, для генерации рандомного числа в бесконечном цикле, данный класс будет обладать всего одним паблик методом, внутри которого он будет испускать сигнал

```c++
#include <QObject>

class RandomGenerator : public QObject
{
    Q_OBJECT
public:
    explicit RandomGenerator(QObject *parent = nullptr);
    ~RandomGenerator() = default;

public slots:
    void generateRandomNum();

signals:
    void signalRandomNum(int num);
};
```

Добавим секундную задержку, чтобы не блокировать поток выполнения

```c++
#include <QRandomGenerator>
#include <QTimer>
#include "randomgenerator.h"

RandomGenerator::RandomGenerator(QObject *parent)
    : QObject{parent}
{
}

void RandomGenerator::generateRandomNum()
{
    QTimer* timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this](){
        int num = QRandomGenerator::global()->bounded(100);
        emit signalRandomNum(num);
    });

    timer->start(1000);
}
```
### Подключаем генератор чисел 

Создаем указатель на генератор чисел и указатель на поток, в котором запустим генерацию чисел 

В данном примере используется forward declaration, т.к. все хэдеры желательно подключать в cpp файлах

Также добавим публиный слот в котором полученное число отправим в чат
```c++
#include <QObject>
#include <tgbot/tgbot.h>

class RandomGenerator;

class RandomBot : public QObject
{
    Q_OBJECT
public:
    RandomBot(const std::string &botToken, QObject *parent = nullptr);
    ~RandomBot();

public slots:
    void slotRandomNum(int num);

private:
    void setupCommands();
    void start();

private:
    TgBot::Bot m_bot;
    RandomGenerator* m_randomGenerator;
    QThread* m_randomGeneratorThread;
};
```

В конструкторе инициализируем объект потока, объект генератора и перемещаем объект генератора в созданный поток

В первом коннекте указываем, что при запуске созданного потока необходимо вызвать метод генерации чисел.

Во втором коннекте соединяем сигнал генератора со слотом в классе бота

Третий и четвертый коннект нужны для корректной очистки памяти при завершении потока

Методом start запускаем выполнение потока

```c++
RandomBot::RandomBot(const std::string &botToken, QObject *parent) : m_bot(botToken)
{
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

void RandomBot::slotRandomNum(int num)
{
    m_bot.getApi().sendMessage(your_chat_id, std::to_string(num));
}
```

Запускаем и видим, что ничего не происходит, хотя бот по прежнему реагирует на команды /subscribe и /reject

Запустим через дебагер и увидим, что сигнал испускается, но слот обработчик не вызывается 

![Debug_1](./img/debug_1.png)
![Debug_2](./img/debug_2.png)

Данная ситуация возникает по причине того, что запуск телеграм бота осуществляется через longPoll в бесконечном цикле, тем самым блокируя основной поток

Добавим выводы потоков в консоль, чтобы убедиться в этом

**main.cpp**
```c++
int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);

    qDebug() << "=== Main started in thread:" << QThread::currentThread();

    RandomBot bot("");

    return a.exec();
}
```

**RandomBot**
```c++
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
```

**RandomGenerator**
```c++
void RandomGenerator::generateRandomNum()
{
    qDebug() << "=== RandomGenerator::generateRandomNum() in thread:" << QThread::currentThread();
    QTimer* timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this](){
        int num = QRandomGenerator::global()->bounded(100);
        emit signalRandomNum(num);
    });

    timer->start(2000);
}
```

![Threads_log](./img/threads_log.png)

Для решения данной проблемы создадим отдельный поток по longPoll

Поскольку longPoll не является qt классом, создадим класс обертку LongPollWorker, который параметром принимает ссылку на объект телеграм бота

```c++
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
```

```c++
#include "longpollworker.h"

LongPollWorker::LongPollWorker(TgBot::Bot &bot, QObject *parent) : m_bot(bot)
{
}

void LongPollWorker::startLongPoll()
{
    try {
        TgBot::TgLongPoll longPoll(m_bot);
        while (!m_stop) longPoll.start();
    }  catch (TgBot::TgException &e) {
        emit signalError(QString::fromStdString(e.what()));
    }
}

void LongPollWorker::stopLongPoll()
{
    m_stop = true;
}
```

Добавляем созданный класс 
```c++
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
```
В методе start создаем отдельный поток для longPoll
```c++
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
```

Слот обработчик ошибки
```c++
void RandomBot::slotLongPollError(const QString &error)
{
    m_bot.getApi().sendMessage(your_chat_id, error.toStdString());
}
```

### Thesis

1) Логику, которую хотим запустить в отдельном потоке выносим в класс, унаследованный от QObject
2) В родительском классе создаем объект потока и объект класса, класс перемещаемый в другой поток не должен иметь родителя!!!
3) При соединении сигнала и слота из разных потоков можно в connect передать пятый параметр, явно указав что объекты находятся в разных потоках
```c++
connect(sender, signal, receiver, slot, Qt::QueuedConnection);
```

Пятый параметр не является обязательным и по умолчанию равен Qt::AutoConnection, означающий что qt сам определит тип соединения