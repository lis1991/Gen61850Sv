// Capture IEC61850-9.2LE stream thread

#pragma once
#include <QThread>
#include <atomic>
#include "SVDecoded.h"

#define WPCAP
#define HAVE_REMOTE
#include "pcap.h"
#undef min

class CCapture : public QThread {
    Q_OBJECT

public:
    // stop - атомарный флаг: старый bool* без синхронизации - гонка данных (UB)
    CCapture(QObject* parent, std::atomic<bool>* stop);
    ~CCapture(void);
    void init(const QString& streamName, const QString& mac);
    void run();
private:
    std::atomic<bool>* stopThread;
    QString streamFilter;
    QString captureMac;
    string streamName;
    pcap_t* pcapHandle;
    void decode(const vector<unsigned char>& raw_data, SVDecoded& res);
    void decode_light(vector<unsigned char>& data, SVDecoded& res);  // Faster, but not so self-explaining
    vector<SVDecoded> dataMeasured;
signals:
    void setCaptureIsRunning(bool);
    // BlockingQueuedConnection: поток захвата блокируется, пока GUI не обработает данные.
    // Раньше передача шла через bool* ready и активное ожидание (гонка данных).
    void displayData(vector<SVDecoded>* data);
};
