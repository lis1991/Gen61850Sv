#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "sidetabs.h"
#include "channel.h"
#include "helpers.h"

#include <QKeyEvent>
#include <QTimer>
#include <QTextCodec>
#include <QComboBox>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent) :
#ifndef Q_OS_WIN
    QMainWindow(parent, Qt::CustomizeWindowHint | Qt::FramelessWindowHint),
#else
    QMainWindow(parent),
#endif
    ui(new Ui::MainWindow), scpiServer(this)
{
    ui->setupUi(this);
    settings.load();

    QFont font = this->font();
    font.setPixelSize(16);
    this->setFont(font);

    // Вертикальные вкладки каналов (неограниченное количество)
    buildUi();

    // Восстановление сохранённых каналов; миграция старого settings.ini делает CSettings::load
    if (settings.channels.isEmpty())
        settings.channels.append(SChannelConfig());
    for (int i = 0; i < settings.channels.count(); i++)
        addChannel(settings.channels.at(i), settings.channels.at(i).title);
    sideTabs->setCurrentIndex(qBound(0, settings.lastTabIndex, sideTabs->count() - 1));

    splash = new Splash(this);
    splash->show();
    srand(time(NULL));
    QTimer::singleShot(rand() % 400 + 50, this, SLOT(splashStep()));

#ifdef WIN32
    const int shiftY = 100;
#else
    const int shiftY = 0;
#endif
    move(0, shiftY);

    virtualKeyboard = new QVirtualKeyboard(this);
    virtualKeyboard->show();

    virtualKeyboard->resize(this->frameGeometry().width(), virtualKeyboard->frameGeometry().height());
    virtualKeyboard->move(0, this->frameGeometry().height() - virtualKeyboard->frameGeometry().height() + 1 + shiftY);

    // Install event filters for all QLineEdit (включая контролы всех каналов)
    installEventFilters(this);
    setFixedSize(size());

    virtualKeyboard->collapse();

#ifdef Q_OS_WIN
    virtualKeyboard->hide();
#endif
}

MainWindow::~MainWindow() {
    persistTabs();
    settings.save();

    // Каналы - потомки MainWindow: удалятся автоматически, их деструкторы
    // корректно остановят потоки генерации/захвата
    delete ui;
}

void MainWindow::buildUi() {
    channelCounter = 0;

    sideTabs = new CSideTabs(this);
    QVBoxLayout* lay = new QVBoxLayout(ui->centralWidget);
    lay->setMargin(0);
    lay->addWidget(sideTabs);

    QObject::connect(sideTabs, SIGNAL(plusClicked()), this, SLOT(onAddChannel()));
    QObject::connect(sideTabs, SIGNAL(pageClosed(QWidget*)), this, SLOT(onChannelClosed(QWidget*)));
    QObject::connect(sideTabs, SIGNAL(renamed(QWidget*)), this, SLOT(onChannelRenamed(QWidget*)));
    QObject::connect(sideTabs, SIGNAL(currentChanged(int)), this, SLOT(onTabsCurrentChanged(int)));
}

CChannel* MainWindow::addChannel(const SChannelConfig& cfg, const QString& title) {
    CChannel* ch = new CChannel(cfg,
                                settings.macFront, settings.frontName,
                                settings.macRear, settings.rearName,
                                this);
    sideTabs->addPage(ch, title, QIcon(":/GenSv/Resources/movies.ico"), true);

    // Шрифт и фильтры клавиатуры для контролов канала
    setFontToChildControls(ch, this->font());
    installEventFilters(ch);

    QObject::connect(ch, SIGNAL(configChanged()), this, SLOT(onChannelConfigChanged()));

    channelCounter++;
    return ch;
}

CChannel* MainWindow::currentChannel() const {
    return qobject_cast<CChannel*>(sideTabs->page(sideTabs->currentIndex()));
}

void MainWindow::persistTabs() {
    settings.channels.clear();
    for (int i = 0; i < sideTabs->count(); i++) {
        CChannel* ch = qobject_cast<CChannel*>(sideTabs->page(i));
        if (!ch)
            continue;
        SChannelConfig cfg = ch->getConfig();
        cfg.title = sideTabs->pageTitle(i);
        settings.channels.append(cfg);
    }
    settings.lastTabIndex = sideTabs->currentIndex();
}

void MainWindow::onAddChannel() {
    SChannelConfig cfg;
    cfg.title = QString(tr("Канал %1")).arg(channelCounter + 1);
    CChannel* ch = addChannel(cfg, cfg.title);
    sideTabs->setCurrentIndex(sideTabs->indexOf(ch));

    persistTabs();
    settings.save();
}

void MainWindow::onChannelClosed(QWidget* page) {
    Q_UNUSED(page); // страница уже удалена панелью
    persistTabs();
    settings.save();
}

void MainWindow::onChannelRenamed(QWidget* page) {
    Q_UNUSED(page);
    persistTabs();
    settings.save();
}

void MainWindow::onTabsCurrentChanged(int row) {
    settings.lastTabIndex = row;
}

void MainWindow::onChannelConfigChanged() {
    persistTabs();
    settings.save();
}

void MainWindow::onKeyPressed(int key) {
    //key = 0x000000FF & key;
    std::string stdStr;
    stdStr.push_back((unsigned char)key);

    QString text(QTextCodec::codecForName("CP1251")->toUnicode(stdStr.data()));// = QString::fromLocal8Bit(ba)
    QKeyEvent *e = new QKeyEvent(QEvent::KeyPress, key, Qt::NoModifier, text);
    QCoreApplication::postEvent(this->focusWidget(), e);
}

bool MainWindow::eventFilter(QObject *object, QEvent *event) {
    QWidget* widget = qobject_cast<QWidget*>(object);
    if (widget != NULL) {
        QString widgetName = widget->metaObject()->className();
        if (widgetName == "QTableWidget") {
            if (event->type() == QEvent::FocusIn) {
                widget->setStyleSheet(QString("QTableWidget QLineEdit {background: #BBDDBB;}"));
            } else if(event->type() == QEvent::FocusOut && !virtualKeyboard->isActiveWindow()) {
                QString bgColorName = palette().color(QPalette::Normal, QPalette::Base).name();
                widget->setStyleSheet(QString("QTableWidget QLineEdit {background:" + bgColorName + ";}"));
            }
        } else {
            if (event->type() == QEvent::FocusIn) {
                widget->setStyleSheet(QString("background: #BBDDBB;"));
            } else if(event->type() == QEvent::FocusOut && !virtualKeyboard->isActiveWindow()) {
                QString bgColorName = palette().color(QPalette::Normal, QPalette::Base).name();
                widget->setStyleSheet(QString("background:" + bgColorName + ";"));
            }
        }
    }
    return false;
}

void MainWindow::splashStep() {
    if (!splash->step())
        splash->hide();
    else
        QTimer::singleShot(rand() % 400 + 50, this, SLOT(splashStep()));
}

void MainWindow::setFontToChildControls(QObject* w, const QFont& f) {
    QObjectList ql = w->children();
    for (int i = 0; i < ql.count(); i++) {
        if (ql[i]->isWidgetType()) {
            setFontToChildControls(ql[i], f);
            QWidget * w = dynamic_cast<QWidget *>(ql[i]);
            if (w) {
                w->setFont(f);
            }
        }
    }
}

void MainWindow::installEventFilters(QObject* w) {
    QObjectList ql = w->children();
    for (int i = 0; i < ql.count(); i++) {
        if (ql[i]->isWidgetType()) {
            installEventFilters(ql[i]);
            QWidget * w = dynamic_cast<QWidget *>(ql[i]);
            if (w) {
                const QString wName = w->metaObject()->className();
                if (wName == "QLineEdit" ||
                    (wName == "QComboBox" && static_cast<QComboBox*>(w)->isEditable()) ||
                    wName == "QTableWidget") {
                        w->installEventFilter(this);
                }
                if (wName == "QLineEdit") {
                    ((QLineEdit*)w)->setCursor(Qt::ArrowCursor);
                }
            }
        }
    }
}

// SCPI-команды применяются к активному каналу
void MainWindow::tcpSetVpp(double Vpp) {
    CChannel* ch = currentChannel();
    if (ch)
        ch->tcpSetVpp(Vpp);
}
void MainWindow::tcpSetIpp(double Ipp) {
    CChannel* ch = currentChannel();
    if (ch)
        ch->tcpSetIpp(Ipp);
}
void MainWindow::tcpSetF(double F) {
    CChannel* ch = currentChannel();
    if (ch)
        ch->tcpSetF(F);
}
void MainWindow::tcpSetPhi(double phi) {
    CChannel* ch = currentChannel();
    if (ch)
        ch->tcpSetPhi(phi);
}
