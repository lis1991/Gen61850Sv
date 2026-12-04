#include "settings.h"

const QString iniName = "settings.ini";

SChannelConfig::SChannelConfig() {
    title = "Канал 1";

    signalShape = SGL_SHAPE_SIN;
    signalAmplitudeUa =
            signalAmplitudeUb =
            signalAmplitudeUc =
            signalAmplitudeUn =
            signalAmplitudeIa =
            signalAmplitudeIb =
            signalAmplitudeIc =
            signalAmplitudeIn = 100.0;

    signalFrequency = 50.0;
    signalPhaseUa =
        signalPhaseUb =
        signalPhaseUc =
        signalPhaseUn =
        signalPhaseIa =
        signalPhaseIb =
        signalPhaseIc =
        signalPhaseIn = 0.0;

    signalDiscrete = DISCRETE_80;
    destinationMac = "01:0C:CD:04:00:01"; // multicast SV по 9-2LE (01-0C-CD-04-xx-xx)
    genStreamId = "sampleStream";
    genMac = "FF:FF:FF:FF:FF:FF";

    captureStreamId = "sampleStream";
    captureMac = "FF:FF:FF:FF:FF:FF";
}

CSettings::CSettings() {
    channels.append(SChannelConfig());
    lastTabIndex = 0;
    langTranslation = LANG_TRANSLATE_RU;
}

SChannelConfig CSettings::readChannelFields(const QSettings& s) const {
    SChannelConfig cfg;
    cfg.title = s.value("title").toString();
    // Миграция со старого ini: заголовка не было
    if (cfg.title.isEmpty())
        cfg.title = "Канал 1";
    cfg.signalShape = static_cast<SGL_SHAPE>(s.value(getIniElementName(IF_SIGNAL_SHAPE)).toUInt());
    cfg.signalAmplitudeUa = s.value(getIniElementName(IF_SIGNAL_AMPLITUDE_UA)).toDouble();
    cfg.signalAmplitudeUb = s.value(getIniElementName(IF_SIGNAL_AMPLITUDE_UB)).toDouble();
    cfg.signalAmplitudeUc = s.value(getIniElementName(IF_SIGNAL_AMPLITUDE_UC)).toDouble();
    cfg.signalAmplitudeUn = s.value(getIniElementName(IF_SIGNAL_AMPLITUDE_UN)).toDouble();
    cfg.signalAmplitudeIa = s.value(getIniElementName(IF_SIGNAL_AMPLITUDE_IA)).toDouble();
    cfg.signalAmplitudeIb = s.value(getIniElementName(IF_SIGNAL_AMPLITUDE_IB)).toDouble();
    cfg.signalAmplitudeIc = s.value(getIniElementName(IF_SIGNAL_AMPLITUDE_IC)).toDouble();
    cfg.signalAmplitudeIn = s.value(getIniElementName(IF_SIGNAL_AMPLITUDE_IN)).toDouble();
    cfg.signalFrequency = s.value(getIniElementName(IF_SIGNAL_FREQUENCY)).toDouble();
    cfg.signalPhaseUa = s.value(getIniElementName(IF_SIGNAL_PHASE_UA)).toDouble();
    cfg.signalPhaseUb = s.value(getIniElementName(IF_SIGNAL_PHASE_UB)).toDouble();
    cfg.signalPhaseUc = s.value(getIniElementName(IF_SIGNAL_PHASE_UC)).toDouble();
    cfg.signalPhaseUn = s.value(getIniElementName(IF_SIGNAL_PHASE_UN)).toDouble();
    cfg.signalPhaseIa = s.value(getIniElementName(IF_SIGNAL_PHASE_IA)).toDouble();
    cfg.signalPhaseIb = s.value(getIniElementName(IF_SIGNAL_PHASE_IB)).toDouble();
    cfg.signalPhaseIc = s.value(getIniElementName(IF_SIGNAL_PHASE_IC)).toDouble();
    cfg.signalPhaseIn = s.value(getIniElementName(IF_SIGNAL_PHASE_IN)).toDouble();
    cfg.signalDiscrete = static_cast<DISCRETE>(s.value(getIniElementName(IF_SIGNAL_DISCRETE)).toUInt());
    cfg.destinationMac = s.value(getIniElementName(IF_DESTINATION_MAC)).toString();
    cfg.genStreamId = s.value(getIniElementName(IF_GEN_STREAM_ID)).toString();
    cfg.genMac = s.value(getIniElementName(IF_GEN_MAC)).toString();
    cfg.captureStreamId = s.value(getIniElementName(IF_CAPTURE_STREAM_ID)).toString();
    cfg.captureMac = s.value(getIniElementName(IF_CAPTURE_MAC)).toString();
    return cfg;
}

void CSettings::writeChannelFields(QSettings& s, const SChannelConfig& cfg) const {
    s.setValue("title", cfg.title);
    s.setValue(getIniElementName(IF_SIGNAL_SHAPE), cfg.signalShape);
    s.setValue(getIniElementName(IF_SIGNAL_AMPLITUDE_UA), cfg.signalAmplitudeUa);
    s.setValue(getIniElementName(IF_SIGNAL_AMPLITUDE_UB), cfg.signalAmplitudeUb);
    s.setValue(getIniElementName(IF_SIGNAL_AMPLITUDE_UC), cfg.signalAmplitudeUc);
    s.setValue(getIniElementName(IF_SIGNAL_AMPLITUDE_UN), cfg.signalAmplitudeUn);
    s.setValue(getIniElementName(IF_SIGNAL_AMPLITUDE_IA), cfg.signalAmplitudeIa);
    s.setValue(getIniElementName(IF_SIGNAL_AMPLITUDE_IB), cfg.signalAmplitudeIb);
    s.setValue(getIniElementName(IF_SIGNAL_AMPLITUDE_IC), cfg.signalAmplitudeIc);
    s.setValue(getIniElementName(IF_SIGNAL_AMPLITUDE_IN), cfg.signalAmplitudeIn);
    s.setValue(getIniElementName(IF_SIGNAL_FREQUENCY), cfg.signalFrequency);
    s.setValue(getIniElementName(IF_SIGNAL_PHASE_UA), cfg.signalPhaseUa);
    s.setValue(getIniElementName(IF_SIGNAL_PHASE_UB), cfg.signalPhaseUb);
    s.setValue(getIniElementName(IF_SIGNAL_PHASE_UC), cfg.signalPhaseUc);
    s.setValue(getIniElementName(IF_SIGNAL_PHASE_UN), cfg.signalPhaseUn);
    s.setValue(getIniElementName(IF_SIGNAL_PHASE_IA), cfg.signalPhaseIa);
    s.setValue(getIniElementName(IF_SIGNAL_PHASE_IB), cfg.signalPhaseIb);
    s.setValue(getIniElementName(IF_SIGNAL_PHASE_IC), cfg.signalPhaseIc);
    s.setValue(getIniElementName(IF_SIGNAL_PHASE_IN), cfg.signalPhaseIn);
    s.setValue(getIniElementName(IF_SIGNAL_DISCRETE), cfg.signalDiscrete);
    s.setValue(getIniElementName(IF_DESTINATION_MAC), cfg.destinationMac);
    s.setValue(getIniElementName(IF_GEN_STREAM_ID), cfg.genStreamId);
    s.setValue(getIniElementName(IF_GEN_MAC), cfg.genMac);
    s.setValue(getIniElementName(IF_CAPTURE_STREAM_ID), cfg.captureStreamId);
    s.setValue(getIniElementName(IF_CAPTURE_MAC), cfg.captureMac);
}

void CSettings::load() {
    QSettings s(iniName, QSettings::IniFormat);

    channels.clear();

    // Каналы (новый формат: массив "channels")
    int cnt = s.beginReadArray(getIniElementName(IF_CHANNELS));
    for (int i = 0; i < cnt; i++) {
        s.setArrayIndex(i);
        channels.append(readChannelFields(s));
    }
    s.endArray();

    if (channels.isEmpty()) {
        // Миграция со старого settings.ini: единственный канал хранился в группе "generator"
        s.beginGroup(getIniElementName(IF_GROUP_GENERATOR));
        SChannelConfig legacy = readChannelFields(s);
        s.endGroup();
        channels.append(legacy);
    }

    lastTabIndex = s.value(getIniElementName(IF_LAST_TAB_INDEX)).toInt();

    s.beginGroup(getIniElementName(IF_GROUP_GENERATOR));
    macFront = s.value(getIniElementName(IF_MAC_FRONT)).toString();
    frontName = s.value(getIniElementName(IF_MAC_FRONT_NAME)).toString();
    macRear = s.value(getIniElementName(IF_MAC_REAR)).toString();
    rearName = s.value(getIniElementName(IF_MAC_REAR_NAME)).toString();
    langTranslation = static_cast<LANG_TRANSLATE>(s.value(getIniElementName(IF_LANG_TRANSLATION)).toUInt());
    s.endGroup();
}

void CSettings::save() {
    QSettings s(iniName, QSettings::IniFormat);

    s.beginWriteArray(getIniElementName(IF_CHANNELS));
    for (int i = 0; i < channels.count(); i++) {
        s.setArrayIndex(i);
        writeChannelFields(s, channels.at(i));
    }
    s.endArray();

    s.setValue(getIniElementName(IF_LAST_TAB_INDEX), lastTabIndex);

    s.beginGroup(getIniElementName(IF_GROUP_GENERATOR));
    // Совместимость: старая версия программы читает первый канал из группы "generator"
    if (!channels.isEmpty())
        writeChannelFields(s, channels.first());
    // macFront/macRear не сохраняем, они забиваются на заводе (как и раньше)
    s.endGroup();
}

const QString CSettings::getIniElementName(const INI_ELEMENT element) const {
    QString res;
    switch(element) {
    case IF_GROUP_GENERATOR:
        res = "generator";
        break;
    case IF_SIGNAL_SHAPE:
        res = "signalShape";
        break;
    case IF_SIGNAL_AMPLITUDE_UA:
        res = "signalAmplitudeUa";
        break;
    case IF_SIGNAL_AMPLITUDE_UB:
        res = "signalAmplitudeUb";
        break;
    case IF_SIGNAL_AMPLITUDE_UC:
        res = "signalAmplitudeUc";
        break;
    case IF_SIGNAL_AMPLITUDE_UN:
        res = "signalAmplitudeUn";
        break;
    case IF_SIGNAL_AMPLITUDE_IA:
        res = "signalAmplitudeIa";
        break;
    case IF_SIGNAL_AMPLITUDE_IB:
        res = "signalAmplitudeIb";
        break;
    case IF_SIGNAL_AMPLITUDE_IC:
        res = "signalAmplitudeIc";
        break;
    case IF_SIGNAL_AMPLITUDE_IN:
        res = "signalAmplitudeIn";
        break;
    case IF_SIGNAL_FREQUENCY:
        res = "signalFrequency";
        break;
    case IF_SIGNAL_PHASE_UA:
        res = "signalPhaseUa";
        break;
    case IF_SIGNAL_PHASE_UB:
        res = "signalPhaseUb";
        break;
    case IF_SIGNAL_PHASE_UC:
        res = "signalPhaseUc";
        break;
    case IF_SIGNAL_PHASE_UN:
        res = "signalPhaseUn";
        break;
    case IF_SIGNAL_PHASE_IA:
        res = "signalPhaseIa";
        break;
    case IF_SIGNAL_PHASE_IB:
        res = "signalPhaseIb";
        break;
    case IF_SIGNAL_PHASE_IC:
        res = "signalPhaseIc";
        break;
    case IF_SIGNAL_PHASE_IN:
        res = "signalPhaseIn";
        break;
    case IF_DESTINATION_MAC:
        res = "destinationMac";
        break;
    case IF_GEN_STREAM_ID:
        res = "genStreamId";
        break;
    case IF_SIGNAL_DISCRETE:
        res = "signalDiscrete";
        break;
    case IF_GEN_MAC:
        res = "genMac";
        break;
    case IF_CAPTURE_STREAM_ID:
        res = "captureStreamId";
        break;
    case IF_CAPTURE_MAC:
        res = "captureMac";
        break;
    case IF_MAC_FRONT:
        res = "macFront";
        break;
    case IF_MAC_REAR:
        res = "macRear";
        break;
    case IF_MAC_FRONT_NAME:
        res = "frontName";
        break;
    case IF_MAC_REAR_NAME:
        res = "rearName";
        break;
    case IF_LANG_TRANSLATION:
        res = "langTranslation";
        break;
    case IF_CHANNELS:
        res = "channels";
        break;
    case IF_LAST_TAB_INDEX:
        res = "lastTabIndex";
        break;
    default:
        throw("");
        break;
    }

    return res;
}
