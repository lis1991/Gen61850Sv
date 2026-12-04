#ifndef SETTINGS_H
#define SETTINGS_H
#include <QSettings>
#include <QList>

// Signal parameters
enum SGL_SHAPE {
    SGL_SHAPE_SIN       = 0,
    SGL_SHAPE_TRIANGLE  = 1,
    SGL_SHAPE_MEANDER   = 2,
    SGL_SHAPE_SAW       = 3,
    SGL_SHAPE_DEFINED   = 4
};

enum DISCRETE {
    DISCRETE_80 = 0,
    DISCRETE_256,
    DISCRETE_640,
    DISCRETE_1280
};

enum LANG_TRANSLATE {
    LANG_TRANSLATE_RU = 0,
    LANG_TRANSLATE_EN
};

// Конфигурация одного канала (одна вертикальная вкладка с полным набором:
// Генератор / Параметры / Поток / Регистратор).
// Имена полей совпадают с прежними полями CSettings и ключами settings.ini.
struct SChannelConfig {
    SChannelConfig();

    QString title;

    SGL_SHAPE signalShape;
    double signalAmplitudeUa;
    double signalAmplitudeUb;
    double signalAmplitudeUc;
    double signalAmplitudeUn;
    double signalAmplitudeIa;
    double signalAmplitudeIb;
    double signalAmplitudeIc;
    double signalAmplitudeIn;
    double signalFrequency;
    double signalPhaseUa;
    double signalPhaseUb;
    double signalPhaseUc;
    double signalPhaseUn;
    double signalPhaseIa;
    double signalPhaseIb;
    double signalPhaseIc;
    double signalPhaseIn;

    // 61850 parameters - for generator
    DISCRETE signalDiscrete;
    QString destinationMac;
    QString genStreamId;
    QString genMac;

    QString captureStreamId;
    QString captureMac;
};

class CSettings : public QSettings
{
public:
    CSettings();
    void load();
    void save();

    // Каналы (вертикальные вкладки). Первый элемент существует всегда.
    QList<SChannelConfig> channels;
    int lastTabIndex; // индекс активной вкладки

    QString macFront;
    QString frontName;
    QString macRear;
    QString rearName;

    LANG_TRANSLATE langTranslation;

private:
    // DRY: чтение/запись полей одного канала. Используется и для массива
    // "channels", и для legacy-ключей группы "generator" (совместимость ini).
    SChannelConfig readChannelFields(const QSettings& s) const;
    void writeChannelFields(QSettings& s, const SChannelConfig& cfg) const;

    enum INI_ELEMENT {
        IF_GROUP_GENERATOR = 0,
        IF_SIGNAL_SHAPE,
        IF_SIGNAL_AMPLITUDE_UA,
        IF_SIGNAL_AMPLITUDE_UB,
        IF_SIGNAL_AMPLITUDE_UC,
        IF_SIGNAL_AMPLITUDE_UN,
        IF_SIGNAL_AMPLITUDE_IA,
        IF_SIGNAL_AMPLITUDE_IB,
        IF_SIGNAL_AMPLITUDE_IC,
        IF_SIGNAL_AMPLITUDE_IN,
        IF_SIGNAL_FREQUENCY,
        IF_SIGNAL_PHASE_UA,
        IF_SIGNAL_PHASE_UB,
        IF_SIGNAL_PHASE_UC,
        IF_SIGNAL_PHASE_UN,
        IF_SIGNAL_PHASE_IA,
        IF_SIGNAL_PHASE_IB,
        IF_SIGNAL_PHASE_IC,
        IF_SIGNAL_PHASE_IN,
        IF_DESTINATION_MAC,
        IF_GEN_STREAM_ID,
        IF_SIGNAL_DISCRETE,
        IF_GEN_MAC,
        IF_CAPTURE_STREAM_ID,
        IF_CAPTURE_MAC,
        IF_MAC_FRONT,
        IF_MAC_FRONT_NAME,
        IF_MAC_REAR,
        IF_MAC_REAR_NAME,
        IF_LANG_TRANSLATION,
        IF_CHANNELS,
        IF_LAST_TAB_INDEX
    };

    const QString getIniElementName(const INI_ELEMENT element) const;
};

#endif // SETTINGS_H
