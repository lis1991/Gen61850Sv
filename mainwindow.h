#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "settings.h"

#include "VirtualKeyboard.h"
#include "splash.h"
#include "TcpServer.h"

namespace Ui {
    class MainWindow;
}

class CSideTabs;
class CChannel;

// Оболочка приложения: вертикальная панель вкладок, каждая вкладка —
// независимый канал (CChannel) с полным набором Генератор/Параметры/Поток/Регистратор.
// Вся работа с каналом теперь внутри CChannel, здесь только управление вкладками,
// SCPI-проксирование в активный канал, клавиатура и сплэш.
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = 0);
    ~MainWindow();

private:
    Ui::MainWindow *ui;
    CSettings settings;

    CSideTabs* sideTabs;
    int channelCounter; // для генерации имён «Канал N»

    TcpServer scpiServer;

    QVirtualKeyboard *virtualKeyboard;
    Splash *splash;

    void buildUi();
    CChannel* addChannel(const SChannelConfig& cfg, const QString& title);
    CChannel* currentChannel() const;
    void persistTabs(); // список каналов -> settings.channels (без записи файла)
    void installEventFilters(QObject* w);
    bool eventFilter(QObject *object, QEvent *event);
    void setFontToChildControls(QObject* w, const QFont& f);

public slots:
    void onKeyPressed(int key);
    void splashStep();

    void tcpSetVpp(double Vpp);
    void tcpSetIpp(double Ipp);
    void tcpSetF(double F);
    void tcpSetPhi(double phi);

private slots:
    void onAddChannel();
    void onChannelClosed(QWidget* page);
    void onChannelRenamed(QWidget* page);
    void onTabsCurrentChanged(int row);
    void onChannelConfigChanged();
};

#endif // MAINWINDOW_H
