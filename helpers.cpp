#include "helpers.h"

#define WPCAP
#define HAVE_REMOTE
#include "pcap.h"
#undef min

#include <QComboBox>
#include <QNetworkInterface>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <qmath.h>

namespace {
    // Версия форка (показывается на загрузочном экране). Задаётся только здесь.
    const QString APP_VERSION = QStringLiteral("1.6.0");
}

// Ключ динамического свойства QComboBox с MAC-адресом интерфейса.
// ВАЖНО: имя должно совпадать с прежним (использовалось в MainWindow),
// чтобы старые settings.ini продолжали работать.
const QString macPropName = "Mac";

QString getAppVersion() {
    return APP_VERSION;
}

QString doubleToStr(const double val, const char digits) {
    QString tmp;
    tmp = QString("%1").arg(val, 0, 'f', digits, '0');
    if ( digits == -1 )
        tmp = tmp.trimmed();

    return tmp;
}

void rmemcpy(unsigned char * dst, const unsigned char * const src, const unsigned int count) {
    for (unsigned int i = 0; i < count; ++i)
        dst[count - 1 - i] = src[i];
}

void uDelay(unsigned int val) {
    if (val > 1000 * 1000 * 1000)
        return;
    //// This does not work under MSVC2013 - sleeping too long
    //std::this_thread::sleep_for(std::chrono::microseconds(val));

    #ifdef WIN32
        LARGE_INTEGER li;
        QueryPerformanceFrequency(&li);
        double PCFreq = double(li.QuadPart)/1000000.0;
        QueryPerformanceCounter(&li);
        __int64 CounterStart = li.QuadPart;
        while (true) {
            QueryPerformanceCounter(&li);
            double sleep = double(li.QuadPart-CounterStart)/PCFreq;
            if (sleep > val)
                break;
        }
    #else
        timespec a;
        clock_gettime(CLOCK_REALTIME, &a);
        ldiv_t t = ldiv(a.tv_nsec + val*1000, 1000000000l);
        timespec ts;
        ts.tv_sec = a.tv_sec + t.quot;
        ts.tv_nsec = t.rem;
        clock_nanosleep(CLOCK_REALTIME, TIMER_ABSTIME, &ts, NULL);
    #endif

}

QString AddrToString(sockaddr* sa)
{
    char s[INET6_ADDRSTRLEN];
    switch (sa->sa_family) {
    case AF_INET:
        inet_ntop(AF_INET, &(((struct sockaddr_in*)sa)->sin_addr), s, INET6_ADDRSTRLEN);
        break;

    case AF_INET6:
        inet_ntop(AF_INET6, &(((struct sockaddr_in6*)sa)->sin6_addr), s, INET6_ADDRSTRLEN);
        break;

    default:
        strncpy(s, "Unknown AF", INET6_ADDRSTRLEN);
        return QString();
    }

    return QString::fromLocal8Bit(s);
}

void fillInterfaceCombo(QComboBox* combo,
                        const QString& macFront, const QString& frontName,
                        const QString& macRear,  const QString& rearName) {
    QList<QNetworkInterface> ifs = QNetworkInterface::allInterfaces();
    for (int i = 0; i < ifs.count(); i++) {
        // Проверяем, что это физический адаптер (длина MAC 17 символов) и это НЕ loopback
        if (ifs.at(i).hardwareAddress().length() == 17 && !(ifs.at(i).flags() & QNetworkInterface::IsLoopBack)) {

            QString ipStr = "---.---.---.---";
            for (int x = 0; x < ifs.at(i).addressEntries().count(); x++) {
                if (ifs.at(i).addressEntries().at(x).ip().protocol() == QAbstractSocket::IPv4Protocol) {
                    ipStr = ifs.at(i).addressEntries().at(x).ip().toString();
                    break;
                }
            }

            QString s = ifs.at(i).hardwareAddress() + " (";
            if (ifs.at(i).hardwareAddress() == macFront) {
                s += frontName;
            } else if (ifs.at(i).hardwareAddress() == macRear) {
                s += rearName;
            } else {
                s += ifs.at(i).humanReadableName(); // имя адаптера, если MAC не совпадает с настройками
            }
            s += ")";

            combo->addItem(s);
            combo->setProperty(QString(macPropName + "%1").arg(combo->count() - 1).toLocal8Bit(), ifs.at(i).hardwareAddress());
        }
    }
}

QString comboMac(const QComboBox* combo, const int index) {
    int i = index == -1 ? combo->currentIndex() : index;
    return combo->property(QString(macPropName + "%1").arg(i).toLocal8Bit()).toString();
}

void selectComboMac(QComboBox* combo, const QString& mac) {
    for (int i = 0; i < combo->count(); i++) {
        if (mac == comboMac(combo, i)) {
            combo->setCurrentIndex(i);
            break;
        }
    }
}

QIcon sineIcon(int size) {
    QPixmap pm(size, size);
    pm.fill(Qt::transparent);

    // Синусоида во всю ширину иконки: 1.5 периода, кривая начинается и заканчивается на осевой
    const double mid = size / 2.0;
    const double amp = size * 0.32;
    const double period = size / 1.5;

    QPainterPath path;
    for (int x = 0; x <= size; x++)
        path.lineTo(x, mid - amp * sin(2 * M_PI * x / period));

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    QPen pen(QColor(21, 101, 192)); // синий #1565C0
    pen.setWidthF(size / 12.0);
    pen.setCapStyle(Qt::RoundCap);
    p.setPen(pen);
    p.drawPath(path);

    return QIcon(pm);
}
