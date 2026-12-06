#ifndef HELPERS_H
#define HELPERS_H
#include <QString>
#include <QIcon>

#ifdef _MSC_VER
#include <ws2tcpip.h>
#else
#include <sys/socket.h> // sockaddr, inet_ntop (раньше включались только через pcap.h)
#include <netinet/in.h>
#endif

class QComboBox;

QString getAppVersion();
QString doubleToStr(const double val, const char digits = -1);
void rmemcpy(unsigned char * dst, const unsigned char * const src, const unsigned int count);
void uDelay(unsigned int val);
QString AddrToString(sockaddr* sa);

// Общие помощники для комбобоксов выбора сетевого интерфейса.
// Раньше логика была продублирована в MainWindow для genMac и captureMac.
void fillInterfaceCombo(QComboBox* combo,
                        const QString& macFront, const QString& frontName,
                        const QString& macRear,  const QString& rearName);
QString comboMac(const QComboBox* combo, const int index = -1);
void selectComboMac(QComboBox* combo, const QString& mac);

// GUID адаптера Windows ("{...}") по MAC-адресу (GetAdaptersAddresses).
// На Windows 10/11 QNetworkInterface::name() для Wi-Fi возвращает имя вида
// "wireless_32768", а не GUID - сравнение с именем \Device\NPF_{GUID} у Npcap
// никогда не совпадало, и генератор/регистратор не запускались на Wi-Fi.
// Пустая строка = MAC не найден или API не отработал (в этом случае вызывающий
// код откатывается к старой логике с именем от Qt).
QString adapterGuidByMac(const QString& mac);

// Иконка вкладки канала - синусоида, рисуется в рантайме (замена Resources/movies.ico)
QIcon sineIcon(int size = 24);

#ifdef WIN32
//int round(double r);
#endif
#endif
