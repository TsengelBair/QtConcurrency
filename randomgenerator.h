#ifndef RANDOMGENERATOR_H
#define RANDOMGENERATOR_H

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

#endif // RANDOMGENERATOR_H
