#pragma once
#include <QThread>
#include <atomic>
#include "genParams.h"
#include "SVPacket.h"
//#include "SyncObject.h"
#include <QTime>

class CGenerator : public QThread {
    Q_OBJECT

public:
    // stop - атомарный флаг: старый bool* без синхронизации - гонка данных (UB)
    CGenerator(QObject* parent, std::atomic<bool>* stop, SGenParams* params);
    ~CGenerator();
    void run();

private:
    std::atomic<bool>* m_Stop;
    SGenParams* genParams;
    SVPacket generatePacket(int& counter);

    EthernetHeader header;

    QTime frameTimer;
    int delayTime;
    void updateDelayTime();
    unsigned int frameCounter; // for output freq control
    unsigned int counterForGeneration;
signals:
    void setGeneratorIsRunning(bool);
};
