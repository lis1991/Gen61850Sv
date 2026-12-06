// Capture IEC61850-9.2LE stream thread

#pragma once
#include <QThread>
#include <atomic>
#include <gsl/gsl>
#include "SVDecoded.h"

#define WPCAP
#define HAVE_REMOTE
#include "pcap.h"
#undef min

class CCapture : public QThread {
    Q_OBJECT

public:
    // stop - атомарный флаг (std::atomic): старый bool* без синхронизации - гонка данных (UB).
    // not_null - "указатель никогда не NULL" на уровне типа (GSL, этап 4 из ANALYSIS.md)
    CCapture(QObject* parent, gsl::not_null<std::atomic<bool>*> stop);
    ~CCapture(void);
    void init(const QString& streamName, const QString& mac);
    void run();
private:
    gsl::not_null<std::atomic<bool>*> stopThread;
    QString streamFilter;
    QString captureMac;
    string streamName;
    pcap_t* pcapHandle;
    void decode(const vector<unsigned char>& raw_data, SVDecoded& res);
    void decode_light(vector<unsigned char>& data, SVDecoded& res);  // Faster, but not so self-explaining
    vector<SVDecoded> dataMeasured;
signals:
    void setCaptureIsRunning(bool);
    // Ошибка инициализации/захвата: текст для пользователя (диалог + статусная строка).
    // Раньше ошибки шли только в qDebug() - окно регистратора выглядело «мёртвым»
    void captureError(QString message);
    // Периодический статус (раз в секунду): всего кадров и кадров нужного потока.
    // Позволяет отличить «захват идёт, но поток не найден» от «захват не запущен»
    void captureStatus(quint64 framesTotal, quint64 framesMatched);
    // BlockingQueuedConnection: поток захвата блокируется, пока GUI не обработает данные.
    // Раньше передача шла через bool* ready и активное ожидание (гонка данных).
    void displayData(vector<SVDecoded>* data);
};
