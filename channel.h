#ifndef CHANNEL_H
#define CHANNEL_H

#include <QWidget>
#include <QLabel>
#include <atomic>
#include "settings.h"
#include "PlotCurve.h"
#include "ShapeDisplay.h"
#include "ShapeDefine.h"
#include "generator.h"
#include "capture.h"

namespace Ui {
    class Channel;
}

// Один канал = одна вертикальная вкладка с полным набором (см. скриншот):
// Генератор + Параметры + Поток + Регистратор.
// Канал самодостаточен: свои параметры, свои потоки генерации/захвата, свой график.
class CChannel : public QWidget {
    Q_OBJECT

public:
    explicit CChannel(const SChannelConfig& cfg,
                      const QString& macFront, const QString& frontName,
                      const QString& macRear,  const QString& rearName,
                      QWidget* parent = 0);
    ~CChannel();

    SChannelConfig getConfig() const;             // UI -> конфиг (для сохранения)
    void applyConfig(const SChannelConfig& cfg);  // конфиг -> UI

public slots:
    // Команды SCPI (приходят от TcpServer через MainWindow, применяются к активному каналу)
    void tcpSetVpp(double Vpp);
    void tcpSetIpp(double Ipp);
    void tcpSetF(double F);
    void tcpSetPhi(double phi);

private slots:
    void setGeneratorIsRunning(bool isRunning);
    void setCaptureIsRunning(bool isRunning);
    void onGenStartStopClick();
    void onCaptureStartStopClick();
    void displayData(vector<SVDecoded>* data);
    void onShapeChanged();
    void onParamsChanged();
    void onApplyClick();
    // Обратная связь от потоков генерации/захвата: ошибки и статусы для пользователя.
    // Раньше результат нажатия «Запустить» был невидим (ошибки шли только в qDebug),
    // а состояние «Запуск…» между кликом и открытием адаптера не отображалось вовсе
    void onGeneratorError(QString message);
    void onGeneratorStatus(quint64 framesSent);
    void onGeneratorFinished(); // штатный останов или ошибка инициализации: чистим указатель и кнопку
    void onCaptureError(QString message);
    void onCaptureStatus(quint64 framesTotal, quint64 framesMatched);
    void onCaptureFinished();

signals:
    void configChanged(); // канал изменил свою конфигурацию (Применить/SCPI) — оболочка сохраняет ini

private:
    Ui::Channel *ui;
    CPlotCurve *chartUI;

    ShapeDisplay* shapeDisplay;
    ShapeDefine* shapeDefine;

    CGenerator *genThread;
    CCapture *captureThread;
    SGenParams *genParams;
    SChannelConfig m_config;

    std::atomic<bool> stopGenThread;
    std::atomic<bool> stopCaptureThread;

    QLabel* genStatusLabel;   // статусная строка генератора рядом с кнопкой
    QLabel* capStatusLabel;   // статусная строка регистратора рядом с кнопкой
    bool genStarting;         // поток создан, но ещё не подтвердил запуск (состояние «Запуск…»)
    bool capStarting;

    QString m_macFront, m_frontName, m_macRear, m_rearName;

    void fillInterfaceCombos();
    void uiToConfig();
    void stopGenerator();
    void stopCapture();
    bool validateParams(QStringList& errors) const; // физическая проверка параметров (Применить/Запустить)
};

#endif // CHANNEL_H
