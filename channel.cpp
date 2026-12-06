#include "channel.h"
#include "ui_channel.h"
#include "helpers.h"
#include <QTest>
#include <QMutexLocker>
#include <QGridLayout>
#include <QMessageBox>

CChannel::CChannel(const SChannelConfig& cfg,
                   const QString& macFront, const QString& frontName,
                   const QString& macRear,  const QString& rearName,
                   QWidget* parent)
    : QWidget(parent),
      stopGenThread(true),
      stopCaptureThread(true),
      m_macFront(macFront),
      m_frontName(frontName),
      m_macRear(macRear),
      m_rearName(rearName)
{
    ui = new Ui::Channel;
    ui->setupUi(this);

    chartUI = new CPlotCurve(CPlotCurve::CURVE, this);

    QPalette palU = chartUI->axisWidget(QwtPlot::yLeft)->palette();
    QPalette palI = chartUI->axisWidget(QwtPlot::yLeft)->palette();

    palU.setColor(QPalette::WindowText, CHART_COLORS::chart_U);
    palU.setColor(QPalette::Text, CHART_COLORS::chart_U);
    palI.setColor(QPalette::WindowText, CHART_COLORS::chart_I);
    palI.setColor(QPalette::Text, CHART_COLORS::chart_I);

    chartUI->addCurve();
    chartUI->setCurveColor(0, QColor(CHART_COLORS::chart_U));
    chartUI->setCurveColor(1, QColor(CHART_COLORS::chart_I));
    chartUI->setAxisTitle(QwtPlot::yLeft, tr("Ua, В"));
    chartUI->setAxisTitle(QwtPlot::yRight, tr("Ia, А"));
    chartUI->axisWidget(QwtPlot::yLeft)->setPalette(palU);
    chartUI->axisWidget(QwtPlot::yRight)->setPalette(palI);

    ui->frameChart->setLayout(new QGridLayout());
    ui->frameChart->layout()->setMargin(0);
    ui->frameChart->layout()->addWidget(chartUI);

    QVBoxLayout *layout = new QVBoxLayout();
    layout->setMargin(0);
    ui->frameShape->setLayout(layout);

    shapeDisplay = new ShapeDisplay();
    layout->addWidget(shapeDisplay);

    shapeDefine = new ShapeDefine();
    shapeDefine->setVisible(false);

    shapeDisplay->setVisible(true);

    genThread = NULL;
    captureThread = NULL;
    genParams = new SGenParams(cfg); // стартовые значения из конфига, ниже перезапишутся из UI

    genStarting = false;
    capStarting = false;

    // Статусные строки рядом с кнопками запуска (создаются кодом, .ui не трогаем):
    // результат нажатия «Запустить» теперь всегда виден - статус, счётчик кадров или ошибка
    genStatusLabel = new QLabel(this);
    genStatusLabel->setWordWrap(true);
    qobject_cast<QGridLayout*>(ui->frame_2->layout())->addWidget(genStatusLabel, 1, 0);

    capStatusLabel = new QLabel(this);
    capStatusLabel->setWordWrap(true);
    QGridLayout* capLay = ui->gridLayout_8;
    QLayoutItem* capSpacer = capLay->itemAtPosition(1, 1); // спейсер уступает место статусу
    if (capSpacer) {
        capLay->removeItem(capSpacer);
        delete capSpacer;
    }
    capLay->addWidget(capStatusLabel, 1, 1);

    fillInterfaceCombos();
    applyConfig(cfg);

    setGeneratorIsRunning(false); // для обновления UI
    setCaptureIsRunning(false);

    QObject::connect(ui->genStartStop, SIGNAL(clicked()), this, SLOT(onGenStartStopClick()));
    QObject::connect(ui->captureStartStop, SIGNAL(clicked()), this, SLOT(onCaptureStartStopClick()));

    QObject::connect(ui->signalShapeSin, &QRadioButton::clicked, this, &CChannel::onShapeChanged);
    QObject::connect(ui->signalShapeSaw, &QRadioButton::clicked, this, &CChannel::onShapeChanged);
    QObject::connect(ui->signalShapeTriangle, &QRadioButton::clicked, this, &CChannel::onShapeChanged);
    QObject::connect(ui->signalShapeMeander, &QRadioButton::clicked, this, &CChannel::onShapeChanged);
    QObject::connect(ui->signalShapeDefined, &QRadioButton::clicked, this, &CChannel::onShapeChanged);

    ui->bnApply->setEnabled(false);

    // DRY: 17 одинаковых connect() заменены одним циклом по списку контролов
    const QList<QLineEdit*> watched = QList<QLineEdit*>()
            << ui->signalAmplitudeUa << ui->signalAmplitudeUb << ui->signalAmplitudeUc << ui->signalAmplitudeUn
            << ui->signalAmplitudeIa << ui->signalAmplitudeIb << ui->signalAmplitudeIc << ui->signalAmplitudeIn
            << ui->signalPhaseUa << ui->signalPhaseUb << ui->signalPhaseUc << ui->signalPhaseUn
            << ui->signalPhaseIa << ui->signalPhaseIb << ui->signalPhaseIc << ui->signalPhaseIn
            << ui->signalFrequency;
    foreach (QLineEdit* le, watched)
        QObject::connect(le, &QLineEdit::textChanged, this, &CChannel::onParamsChanged);

    QObject::connect(ui->bnApply, &QPushButton::clicked, this, &CChannel::onApplyClick);
}

CChannel::~CChannel() {
    // Останавливаем потоки: важно делать это до разрушения UI (потоки шлют сигналы в слоты канала)
    stopGenerator();
    stopCapture();
    delete genParams;
    delete ui;
}

void CChannel::fillInterfaceCombos() {
    // DRY: заполнение было продублировано для genMac/captureMac, теперь общий helper
    fillInterfaceCombo(ui->genMac, m_macFront, m_frontName, m_macRear, m_rearName);
    fillInterfaceCombo(ui->captureMac, m_macFront, m_frontName, m_macRear, m_rearName);
}

void CChannel::uiToConfig() {
    if (ui->signalShapeSin->isChecked())
        m_config.signalShape = SGL_SHAPE_SIN;
    else if (ui->signalShapeTriangle->isChecked())
        m_config.signalShape = SGL_SHAPE_TRIANGLE;
    else if (ui->signalShapeMeander->isChecked())
        m_config.signalShape = SGL_SHAPE_MEANDER;
    else if (ui->signalShapeSaw->isChecked())
        m_config.signalShape = SGL_SHAPE_SAW;
    else if (ui->signalShapeDefined->isChecked())
        m_config.signalShape = SGL_SHAPE_DEFINED;

    m_config.signalAmplitudeUa = ui->signalAmplitudeUa->text().toDouble();
    m_config.signalAmplitudeUb = ui->signalAmplitudeUb->text().toDouble();
    m_config.signalAmplitudeUc = ui->signalAmplitudeUc->text().toDouble();
    m_config.signalAmplitudeUn = ui->signalAmplitudeUn->text().toDouble();

    m_config.signalAmplitudeIa = ui->signalAmplitudeIa->text().toDouble();
    m_config.signalAmplitudeIb = ui->signalAmplitudeIb->text().toDouble();
    m_config.signalAmplitudeIc = ui->signalAmplitudeIc->text().toDouble();
    m_config.signalAmplitudeIn = ui->signalAmplitudeIn->text().toDouble();
    m_config.signalFrequency = ui->signalFrequency->text().toDouble();
    m_config.signalPhaseUa = ui->signalPhaseUa->text().toDouble();
    m_config.signalPhaseUb = ui->signalPhaseUb->text().toDouble();
    m_config.signalPhaseUc = ui->signalPhaseUc->text().toDouble();
    m_config.signalPhaseUn = ui->signalPhaseUn->text().toDouble();
    m_config.signalPhaseIa = ui->signalPhaseIa->text().toDouble();
    m_config.signalPhaseIb = ui->signalPhaseIb->text().toDouble();
    m_config.signalPhaseIc = ui->signalPhaseIc->text().toDouble();
    m_config.signalPhaseIn = ui->signalPhaseIn->text().toDouble();

    m_config.destinationMac = ui->destinationMac->text();
    m_config.genStreamId = ui->genStreamId->text();

    if (ui->discrete80->isChecked())
        m_config.signalDiscrete = DISCRETE_80;
    else if (ui->discrete256->isChecked())
        m_config.signalDiscrete = DISCRETE_256;
    else if (ui->discrete640->isChecked())
        m_config.signalDiscrete = DISCRETE_640;
    else if (ui->discrete1280->isChecked())
        m_config.signalDiscrete = DISCRETE_1280;

    m_config.genMac = comboMac(ui->genMac);
    m_config.captureStreamId = ui->captureStreamId->text();
    m_config.captureMac = comboMac(ui->captureMac);
}

SChannelConfig CChannel::getConfig() const {
    return m_config;
}

void CChannel::applyConfig(const SChannelConfig& cfg) {
    m_config = cfg;

    ui->signalShapeSin->setChecked(m_config.signalShape == SGL_SHAPE_SIN);
    ui->signalShapeTriangle->setChecked(m_config.signalShape == SGL_SHAPE_TRIANGLE);
    ui->signalShapeMeander->setChecked(m_config.signalShape == SGL_SHAPE_MEANDER);
    ui->signalShapeSaw->setChecked(m_config.signalShape == SGL_SHAPE_SAW);
    ui->signalShapeDefined->setChecked(m_config.signalShape == SGL_SHAPE_DEFINED);
    onShapeChanged();

    ui->signalAmplitudeUa->setText(doubleToStr(m_config.signalAmplitudeUa));
    ui->signalAmplitudeUb->setText(doubleToStr(m_config.signalAmplitudeUb));
    ui->signalAmplitudeUc->setText(doubleToStr(m_config.signalAmplitudeUc));
    ui->signalAmplitudeUn->setText(doubleToStr(m_config.signalAmplitudeUn));
    ui->signalAmplitudeIa->setText(doubleToStr(m_config.signalAmplitudeIa));
    ui->signalAmplitudeIb->setText(doubleToStr(m_config.signalAmplitudeIb));
    ui->signalAmplitudeIc->setText(doubleToStr(m_config.signalAmplitudeIc));
    ui->signalAmplitudeIn->setText(doubleToStr(m_config.signalAmplitudeIn));
    ui->signalFrequency->setText(doubleToStr(m_config.signalFrequency));
    ui->signalPhaseUa->setText(doubleToStr(m_config.signalPhaseUa));
    ui->signalPhaseUb->setText(doubleToStr(m_config.signalPhaseUb));
    ui->signalPhaseUc->setText(doubleToStr(m_config.signalPhaseUc));
    ui->signalPhaseUn->setText(doubleToStr(m_config.signalPhaseUn));
    ui->signalPhaseIa->setText(doubleToStr(m_config.signalPhaseIa));
    ui->signalPhaseIb->setText(doubleToStr(m_config.signalPhaseIb));
    ui->signalPhaseIc->setText(doubleToStr(m_config.signalPhaseIc));
    ui->signalPhaseIn->setText(doubleToStr(m_config.signalPhaseIn));

    ui->destinationMac->setText(m_config.destinationMac);
    ui->genStreamId->setText(m_config.genStreamId);

    ui->discrete80->setChecked(m_config.signalDiscrete == DISCRETE_80);
    ui->discrete256->setChecked(m_config.signalDiscrete == DISCRETE_256);
    ui->discrete640->setChecked(m_config.signalDiscrete == DISCRETE_640);
    ui->discrete1280->setChecked(m_config.signalDiscrete == DISCRETE_1280);

    selectComboMac(ui->genMac, m_config.genMac);
    ui->captureStreamId->setText(m_config.captureStreamId);
    selectComboMac(ui->captureMac, m_config.captureMac);

    ui->bnApply->setEnabled(false);
}

void CChannel::onParamsChanged() {
    ui->bnApply->setEnabled(true);
}

void CChannel::onApplyClick() {
    uiToConfig();

    // Физическая проверка параметров: невоспроизводимые - не применяем
    QStringList errors;
    if (!validateParams(errors)) {
        QMessageBox::warning(this, tr("Некорректные параметры"), errors.join("\n"));
        return;
    }

    // БЕЗ внешнего QMutexLocker: operator= сам блокирует оба мьютекса.
    // Раньше двойная блокировка одного QMutex одним потоком (QMutex
    // неселф-рекурсивный) зависала навсегда - пункт 2 из замечаний
    *genParams = SGenParams(m_config);

    emit configChanged();
    ui->bnApply->setEnabled(false);
}

void CChannel::setGeneratorIsRunning(bool isRunning) {
    genStarting = false; // поток подтвердил/опроверг запуск - состояние «Запуск…» завершено
    QString bnTxt = isRunning ? tr("Остановить") : tr("Запустить");
    ui->genStartStop->setText(bnTxt);
    ui->groupShape->setEnabled(!isRunning);
    ui->group61850->setEnabled(!isRunning);
    shapeDefine->setEnabled(!isRunning);

    QIcon img(isRunning?":/GenSv/Resources/stop_button.gif":":/GenSv/Resources/start_button.gif");
    ui->genStartStop->setIcon(img);

    // Текстовый статус дублирует состояние кнопки: пока не пошли счётчики кадров, видно «Идёт генерация…»
    genStatusLabel->setText(isRunning ? tr("Идёт генерация…") : tr("Остановлен"));
    genStatusLabel->setStyleSheet(isRunning ? "color: green; font-weight: bold;" : "");
}

void CChannel::setCaptureIsRunning(bool isRunning) {
    capStarting = false; // поток подтвердил/опроверг запуск - состояние «Запуск…» завершено
    QString bnTxt = isRunning ? tr("Остановить") : tr("Запустить");
    ui->captureStartStop->setText(bnTxt);
    ui->groupCaptureParams->setEnabled(!isRunning);

    QIcon img(isRunning?":/GenSv/Resources/stop_button.gif":":/GenSv/Resources/start_button.gif");
    ui->captureStartStop->setIcon(img);

    // Пока данные не пошли на график, видно, что захват запущен и ждёт поток
    capStatusLabel->setText(isRunning ? tr("Идёт запись, ожидаются данные…") : tr("Остановлен"));
    capStatusLabel->setStyleSheet(isRunning ? "color: green; font-weight: bold;" : "");
}

void CChannel::stopGenerator() {
    if (genThread != NULL) {
        stopGenThread = true;
        // Повторный клик на время останова запрещён: вложенный вызов обнулил бы
        // genThread, и внешний цикл разыменовал бы NULL (крэш)
        ui->genStartStop->setEnabled(false);
        // qWait обрабатывает события: если поток заблокирован в BlockingQueuedConnection
        // (передача данных на график), слот всё равно выполнится и поток завершится.
        // Внутри цикла сработает onGeneratorFinished() и сам обнулит genThread
        while(genThread != NULL && genThread->isRunning())
            QTest::qWait( 50 );
        // Подстраховка: если finished() ещё в очереди событий - удаляем через deleteLater,
        // чтобы не было двойного удаления, когда слот всё же выполнится
        if (genThread != NULL) {
            genThread->deleteLater();
            genThread = NULL;
        }
        ui->genStartStop->setEnabled(true);
    }
}

void CChannel::stopCapture() {
    if (captureThread != NULL) {
        stopCaptureThread = true;
        // Аналогично stopGenerator: защита от повторного клика и NULL
        ui->captureStartStop->setEnabled(false);
        while(captureThread != NULL && captureThread->isRunning())
            QTest::qWait( 50 );
        // Подстраховка: аналогично stopGenerator (deleteLater вместо delete)
        if (captureThread != NULL) {
            captureThread->deleteLater();
            captureThread = NULL;
        }
        ui->captureStartStop->setEnabled(true);
    }
}

void CChannel::onGenStartStopClick() {
    if (genThread != NULL) {
        stopGenerator();
    } else {
        uiToConfig();
        emit configChanged(); // сохранение настроек делает оболочка

        // Физическая проверка: невоспроизводимый сигнал не запускаем
        QStringList errors;
        if (!validateParams(errors)) {
            QMessageBox::warning(this, tr("Некорректные параметры"), errors.join("\n"));
            return;
        }

        // БЕЗ внешнего QMutexLocker: operator= сам блокирует оба мьютекса.
        // Раньше тот же QMutex блокировался дважды одним потоком -
        // кнопка «Запустить» зависала навсегда (пункт 3 из замечаний)
        *genParams = SGenParams(m_config);
        ui->bnApply->setEnabled(false);

        // Немедленная обратная связь: до подтверждения от потока кнопка в состоянии «Запуск…».
        // Раньше UI менялся только после успешного открытия адаптера Npcap, а при ошибке
        // инициализации не менялся вообще (ошибки шли только в qDebug)
        genStarting = true;
        ui->genStartStop->setText(tr("Запуск…"));
        ui->genStartStop->setEnabled(false);
        genStatusLabel->setText(tr("Запуск: поиск сетевого интерфейса…"));
        genStatusLabel->setStyleSheet("");

        stopGenThread = false;
        genThread = new CGenerator(this, &stopGenThread, genParams);
        // Ошибки/статус/завершение потока - в GUI: успех, отказ и причина теперь различимы
        QObject::connect(genThread, SIGNAL(generatorError(QString)), this, SLOT(onGeneratorError(QString)));
        QObject::connect(genThread, SIGNAL(generatorStatus(quint64)), this, SLOT(onGeneratorStatus(quint64)));
        QObject::connect(genThread, SIGNAL(finished()), this, SLOT(onGeneratorFinished()));
        genThread->start();
    }
}

void CChannel::onCaptureStartStopClick() {
    if (captureThread != NULL) {
        stopCapture();
    } else {
        uiToConfig();
        emit configChanged();

        // Немедленная обратная связь: аналогично генератору
        capStarting = true;
        ui->captureStartStop->setText(tr("Запуск…"));
        ui->captureStartStop->setEnabled(false);
        capStatusLabel->setText(tr("Запуск: поиск сетевого интерфейса…"));
        capStatusLabel->setStyleSheet("");

        stopCaptureThread = false;
        captureThread = new CCapture(this, &stopCaptureThread);
        QObject::connect(captureThread, SIGNAL(captureError(QString)), this, SLOT(onCaptureError(QString)));
        QObject::connect(captureThread, SIGNAL(captureStatus(quint64,quint64)), this, SLOT(onCaptureStatus(quint64,quint64)));
        QObject::connect(captureThread, SIGNAL(finished()), this, SLOT(onCaptureFinished()));
        captureThread->init(m_config.captureStreamId, m_config.captureMac);
        captureThread->start(QThread::HighPriority);
    }
}

// Ошибка потока генерации: диалог + красный статус вместо невидимого qDebug
void CChannel::onGeneratorError(QString message) {
    genStatusLabel->setText(message);
    genStatusLabel->setStyleSheet("color: red;");
    QMessageBox::warning(this, tr("Генератор"), message);
}

// Периодический статус генератора: видимое подтверждение работы + счётчик кадров
void CChannel::onGeneratorStatus(quint64 framesSent) {
    genStatusLabel->setText(tr("Идёт генерация, отправлено кадров: %1").arg(framesSent));
    genStatusLabel->setStyleSheet("color: green; font-weight: bold;");
}

// Поток генерации завершился (штатный останов ИЛИ ошибка инициализации):
// чистим указатель и возвращаем кнопку. Раньше после неудачного запуска
// genThread оставался не-NULL, и следующий клик уходил в тихую «очистку»
void CChannel::onGeneratorFinished() {
    genStarting = false;
    if (genThread != NULL) {
        genThread->deleteLater();
        genThread = NULL;
    }
    ui->genStartStop->setEnabled(true);
}

// Ошибка потока захвата: диалог + красный статус вместо невидимого qDebug
void CChannel::onCaptureError(QString message) {
    capStatusLabel->setText(message);
    capStatusLabel->setStyleSheet("color: red;");
    QMessageBox::warning(this, tr("Регистратор"), message);
}

// Статус захвата: видно и «данные идут», и «захват жив, но нужный поток не найден»
void CChannel::onCaptureStatus(quint64 framesTotal, quint64 framesMatched) {
    if (framesMatched > 0) {
        capStatusLabel->setText(tr("Идёт запись, кадров потока: %1").arg(framesMatched));
        capStatusLabel->setStyleSheet("color: green; font-weight: bold;");
    } else {
        capStatusLabel->setText(tr("Идёт запись, принято кадров: %1. Поток «%2» не найден - проверьте ID потока и интерфейс")
                                    .arg(framesTotal).arg(m_config.captureStreamId));
        capStatusLabel->setStyleSheet("color: orange;");
    }
}

// Поток захвата завершился: чистим указатель и возвращаем кнопку (аналогично onGeneratorFinished)
void CChannel::onCaptureFinished() {
    capStarting = false;
    if (captureThread != NULL) {
        captureThread->deleteLater();
        captureThread = NULL;
    }
    ui->captureStartStop->setEnabled(true);
}

void CChannel::displayData(vector<SVDecoded>* data) {
    QVector<double> x, U, I;
    size_t total = 0;
    for (unsigned int i = 0; i < data->size(); ++i)
        total += data->at(i).Ua.size();

    // Оптимизация: заранее резервируем объём, чтобы не реаллокировать на каждом push_back
    x.reserve(total);
    U.reserve(total);
    I.reserve(total);

    int cnt = 0;
    for (unsigned int i = 0; i < data->size(); ++i) {
        for (int j = 0; j < data->at(i).Ua.size(); ++j) {
            U.push_back(data->at(i).Ua.at(j));
            I.push_back(data->at(i).Ia.at(j));
            x.push_back(cnt++);
        }
    }

    chartUI->setData(0, x, U);
    chartUI->setData(1, x, I);
    chartUI->doAutoScale();
}

void CChannel::onShapeChanged() {
    ShapeDisplay::DISPLAY_SHAPE shape = ShapeDisplay::DISPLAY_SHAPE_NONE;

    if (ui->signalShapeDefined->isChecked()) {
        ui->frameShape->layout()->removeWidget(shapeDisplay);
        ui->frameShape->layout()->addWidget(shapeDefine);

        shapeDefine->setVisible(true);
        shapeDisplay->setVisible(false);
    } else {
        ui->frameShape->layout()->removeWidget(shapeDefine);
        ui->frameShape->layout()->addWidget(shapeDisplay);

        shapeDefine->setVisible(false);
        shapeDisplay->setVisible(true);

        if (ui->signalShapeSin->isChecked())
            shape = ShapeDisplay::DISPLAY_SHAPE_SIN;
        if (ui->signalShapeTriangle->isChecked())
            shape = ShapeDisplay::DISPLAY_SHAPE_TRIANGLE;
        if (ui->signalShapeSaw->isChecked())
            shape = ShapeDisplay::DISPLAY_SHAPE_SAW;
        if (ui->signalShapeMeander->isChecked())
            shape = ShapeDisplay::DISPLAY_SHAPE_MEANDER;

        shapeDisplay->setShape(shape);
    }
}


// Проверка физической воспроизводимости параметров (реальные формулы).
// false = сигнал физически невозможно сгенерировать/передать; errors - причины.
bool CChannel::validateParams(QStringList& errors) const {
    const double f = m_config.signalFrequency;

    // 1) Период сигнала T = 1/f существует только при f > 0; в генераторе
    //    ещё и период точки = 50*N/f - при f <= 0 деление на ноль
    if (!(f > 0))
        errors << tr("Частота: должно быть f > 0 Гц (период T = 1/f не существует)");

    // 2) Теорема Котельникова (Найквист): частота дискретизации
    //    f_д = N*50 Гц; физически воспроизводимы только частоты f <= f_д/2
    const double fDiscr = 50.0 * SGenParams::framesPerPeriod(m_config.signalDiscrete);
    if (f > 0 && f > fDiscr / 2.0)
        errors << tr("Частота %1 Гц выше Найквиста (f_д/2 = %2 Гц, f_д = %3 Гц) - алиасинг")
                    .arg(f, 0, 'f', 1).arg(fDiscr / 2, 0, 'f', 1).arg(fDiscr, 0, 'f', 0);

    // 3) Амплитуда физически неотрицательна (модуль вектора; отрицательная
    //    амплитуда - это сдвиг фазы на 180 градусов)
    const double ampU[4] = { m_config.signalAmplitudeUa, m_config.signalAmplitudeUb,
                             m_config.signalAmplitudeUc, m_config.signalAmplitudeUn };
    const double ampI[4] = { m_config.signalAmplitudeIa, m_config.signalAmplitudeIb,
                             m_config.signalAmplitudeIc, m_config.signalAmplitudeIn };
    const char* namesU[4] = { "Ua", "Ub", "Uc", "Un" };
    const char* namesI[4] = { "Ia", "Ib", "Ic", "In" };
    for (int i = 0; i < 4; ++i) {
        if (ampU[i] < 0)
            errors << tr("Амплитуда %1 = %2 В < 0 - физически некорректно")
                          .arg(namesU[i]).arg(ampU[i], 0, 'f', 1);
        if (ampI[i] < 0)
            errors << tr("Амплитуда %1 = %2 А < 0 - физически некорректно")
                          .arg(namesI[i]).arg(ampI[i], 0, 'f', 1);
    }

    // 4) Гармоники формы «Произвольная»: частота k-й гармоники равна k*f и
    //    тоже обязана проходить Найквист; амплитуды Ak неотрицательны
    SGenParams p; // читает текущий _shape.sgl
    double sumAk = 1.0;
    if (m_config.signalShape == SGL_SHAPE_DEFINED) {
        if (p.Ak.size() < 2)
            errors << tr("Форма «Произвольная»: в _shape.sgl нет гармоник");
        sumAk = 0.0;
        for (int k = 0; k < (int)p.Ak.size(); ++k) {
            if (p.Ak[k] < 0)
                errors << tr("Гармоника %1: Ak = %2 < 0").arg(k).arg(p.Ak[k], 0, 'f', 1);
            sumAk += qAbs(p.Ak[k]);
            if (k >= 1 && f > 0 && k * f > fDiscr / 2.0)
                errors << tr("Гармоника %1 (%2 Гц) выше Найквиста (%3 Гц)")
                              .arg(k).arg(k * f, 0, 'f', 1).arg(fDiscr / 2, 0, 'f', 1);
        }
    }

    // 5) Переполнение int32: выборка в кадре = A * 100 (В) / 1000 (А) * Сумма|Ak|
    //    обязана помещаться в 32-битный int (2^31 - 1), иначе сигнал искажается
    const double uLimit = 2147483647.0 / (100.0 * sumAk);
    const double iLimit = 2147483647.0 / (1000.0 * sumAk);
    for (int i = 0; i < 4; ++i) {
        if (ampU[i] > uLimit)
            errors << tr("Амплитуда %1 = %2 В: A*100*|Ak| превышает int32 (макс. %3 В)")
                          .arg(namesU[i]).arg(ampU[i], 0, 'f', 1).arg(uLimit, 0, 'f', 1);
        if (ampI[i] > iLimit)
            errors << tr("Амплитуда %1 = %2 А: A*1000*|Ak| превышает int32 (макс. %3 А)")
                          .arg(namesI[i]).arg(ampI[i], 0, 'f', 1).arg(iLimit, 0, 'f', 1);
    }

    return errors.isEmpty();
}

void CChannel::tcpSetVpp(double Vpp) {
    {
        QMutexLocker ml(&genParams->mutexRef());
        genParams->Ua_A = genParams->Ub_A = genParams->Uc_A = genParams->Un_A = Vpp;
    }
    m_config.signalAmplitudeUa =
        m_config.signalAmplitudeUb =
        m_config.signalAmplitudeUc =
        m_config.signalAmplitudeUn = Vpp;
    applyConfig(m_config);
    emit configChanged();
}

void CChannel::tcpSetIpp(double Ipp) {
    {
        QMutexLocker ml(&genParams->mutexRef());
        genParams->Ia_A = genParams->Ib_A = genParams->Ic_A = genParams->In_A = Ipp;
    }
    m_config.signalAmplitudeIa =
        m_config.signalAmplitudeIb =
        m_config.signalAmplitudeIc =
        m_config.signalAmplitudeIn = Ipp;
    applyConfig(m_config);
    emit configChanged();
}

void CChannel::tcpSetF(double F) {
    {
        QMutexLocker ml(&genParams->mutexRef());
        genParams->freq = F;
    }
    m_config.signalFrequency = F;
    applyConfig(m_config);
    emit configChanged();
}

void CChannel::tcpSetPhi(double phi) {
    {
        QMutexLocker ml(&genParams->mutexRef());
        genParams->Ua_G =
            genParams->Ub_G =
            genParams->Uc_G =
            genParams->Un_G = phi;
        genParams->Ia_G =
            genParams->Ib_G =
            genParams->Ic_G =
            genParams->In_G = phi;
    }
    m_config.signalPhaseUa =
        m_config.signalPhaseUb =
        m_config.signalPhaseUc =
        m_config.signalPhaseUn =
        m_config.signalPhaseIa =
        m_config.signalPhaseIb =
        m_config.signalPhaseIc =
        m_config.signalPhaseIn = phi;
    applyConfig(m_config);
    emit configChanged();
}
