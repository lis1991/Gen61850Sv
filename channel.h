#ifndef CHANNEL_H
#define CHANNEL_H

#include <QWidget>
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

// Содержимое scroll area канала: ширину всегда задаёт вьюпорт, а не минимальные
// размеры вкладок. Иначе у каналов, скрытых на момент показа окна, внутренний
// виджет остаётся с раздутым минимальным размером (QTabWidget::minimumSizeHint
// считается как max по всем вкладкам, включая Регистратор с QwtPlot),
// QScrollArea расширяет содержимое под него - и на всех вкладках такого канала
// появляется горизонтальная прокрутка (Канал 1 при старте всегда показан и
// потому чистый, каждый следующий - с прокруткой).
// Высотный хинт сохраняем: вертикальная прокрутка работает как раньше.
class CScrollContents : public QWidget {
public:
    explicit CScrollContents(QWidget* parent = 0);
protected:
    QSize minimumSizeHint() const;
};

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
    void onGenError(QString msg);        // ошибка потока генерации (вместо молчаливого qDebug)
    void onCaptureError(QString msg);    // ошибка потока регистрации
    void onGenStartStopClick();
    void onCaptureStartStopClick();
    void displayData(vector<SVDecoded>* data);
    void onShapeChanged();
    void onParamsChanged();
    void onApplyClick();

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

    QString m_macFront, m_frontName, m_macRear, m_rearName;

    void fillInterfaceCombos();
    void uiToConfig();
    void stopGenerator();
    void stopCapture();
    bool validateParams(QStringList& errors) const; // физическая проверка параметров (Применить/Запустить)
};

#endif // CHANNEL_H
