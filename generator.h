#pragma once
#include <QThread>
#include <atomic>
#include <gsl/gsl>
#include "genParams.h"
#include "SVPacket.h"
//#include "SyncObject.h"
#include <QTime>

class CGenerator : public QThread {
    Q_OBJECT

public:
    // stop - атомарный флаг (std::atomic): старый bool* без синхронизации - гонка данных (UB).
    // not_null - "указатель никогда не NULL" на уровне типа (GSL, этап 4 из ANALYSIS.md)
    CGenerator(QObject* parent, gsl::not_null<std::atomic<bool>*> stop, gsl::not_null<SGenParams*> params);
    ~CGenerator();
    void run();

private:
    gsl::not_null<std::atomic<bool>*> m_Stop;
    gsl::not_null<SGenParams*> genParams;
    SVPacket generatePacket(int& counter);

    EthernetHeader header;

    QTime frameTimer;
    int delayTime;
    void updateDelayTime();
    unsigned int frameCounter; // for output freq control
    unsigned int counterForGeneration;
signals:
    void setGeneratorIsRunning(bool);
    void genError(QString); // человекочитаемая причина неудачи запуска (для GUI вместо qDebug)
};
