#include "sidetabs.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QPainter>

namespace {
    const int SIDE_WIDTH  = 140;  // ширина панели вкладок (140 - чтобы "Канал NN" не обрезался)
    const int ITEM_HEIGHT = 42;
    const int CLOSE_SIZE  = 14;   // размер крестика
    const int ROLE_CLOSABLE = Qt::UserRole + 1;  // признак закрываемой вкладки
}

//////////////////////////////////////////////////////////////////////////////////////////
// CNavList

CNavList::CNavList(QWidget* parent) : QListWidget(parent) {
    setIconSize(QSize(24, 24));
    setEditTriggers(QAbstractItemView::DoubleClicked); // редактируются только элементы с флагом ItemIsEditable
    setUniformItemSizes(true);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn); // полоса постоянна: её появление не перекрывает крестики вкладок
    setWordWrap(false);
}

void CNavList::fitItemsToViewport() {
    // Ширина элементов подгоняется под viewport (уже с учётом постоянной
    // полосы прокрутки), поэтому крестик всегда в видимой части элемента
    const int w = qMax(viewport()->width() - 2, 80);
    for (int row = 0; row < count(); row++) {
        QListWidgetItem* it = item(row);
        if (it)
            it->setSizeHint(QSize(w, ITEM_HEIGHT));
    }
}

void CNavList::resizeEvent(QResizeEvent* e) {
    QListWidget::resizeEvent(e);
    fitItemsToViewport();
    viewport()->update(); // перерисовать крестики
}

QRect CNavList::closeButtonRect(const QRect& r) const {
    return QRect(r.right() - CLOSE_SIZE - 2, r.top() + (r.height() - CLOSE_SIZE) / 2,
                 CLOSE_SIZE, CLOSE_SIZE);
}

bool CNavList::isClosable(const QModelIndex& index) const {
    return index.data(ROLE_CLOSABLE).toBool();
}

void CNavList::mousePressEvent(QMouseEvent* e) {
    QModelIndex index = indexAt(e->pos());
    if (index.isValid() && e->button() == Qt::LeftButton &&
            isClosable(index) && closeButtonRect(visualRect(index)).contains(e->pos())) {
        emit closeRequested(index.row());
        return; // клик по крестику не выбирает вкладку и не запускает переименование
    }
    QListWidget::mousePressEvent(e);
}

void CNavList::paintEvent(QPaintEvent* e) {
    QListWidget::paintEvent(e);

    QPainter p(viewport());
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(viewport()->palette().color(QPalette::WindowText), 1.6));
    for (int row = 0; row < count(); row++) {
        QListWidgetItem* it = item(row);
        if (!it || !it->data(ROLE_CLOSABLE).toBool())
            continue;
        const QRect r = closeButtonRect(visualItemRect(it));
        p.drawLine(r.left(), r.top(), r.right(), r.bottom());
        p.drawLine(r.left(), r.bottom(), r.right(), r.top());
    }
}

//////////////////////////////////////////////////////////////////////////////////////////
// CSideTabs

CSideTabs::CSideTabs(QWidget* parent) : QWidget(parent) {
    list = new CNavList(this);
    stack = new QStackedWidget(this);
    bnPlus = new QToolButton(this);
    bnPlus->setText("+");
    bnPlus->setMinimumHeight(28);
    // По умолчанию QToolButton Fixed по горизонтали и не тянется лэйаутом -
    // растягиваем на ширину панели (до границ вкладки)
    bnPlus->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    QWidget* side = new QWidget(this);
    side->setFixedWidth(SIDE_WIDTH);
    QVBoxLayout* sideLay = new QVBoxLayout(side);
    sideLay->setContentsMargins(5, 0, 5, 5); // поля кнопки «+»: слева и снизу 5px
    sideLay->setSpacing(2);
    sideLay->addWidget(list, 1);
    sideLay->addWidget(bnPlus, 0);

    QHBoxLayout* lay = new QHBoxLayout(this);
    lay->setMargin(0);
    lay->setSpacing(0);
    lay->addWidget(side, 0);
    lay->addWidget(stack, 1);

    QObject::connect(list, SIGNAL(currentRowChanged(int)), this, SLOT(onCurrentRowChanged(int)));
    QObject::connect(list, SIGNAL(closeRequested(int)), this, SLOT(onCloseRequested(int)));
    QObject::connect(list, SIGNAL(itemChanged(QListWidgetItem*)), this, SLOT(onItemChanged(QListWidgetItem*)));
    QObject::connect(bnPlus, SIGNAL(clicked()), this, SIGNAL(plusClicked()));
}

int CSideTabs::addPage(QWidget* page, const QString& title, const QIcon& icon, bool closable) {
    stack->addWidget(page);

    QListWidgetItem* it = new QListWidgetItem(icon, title, list);
    it->setSizeHint(QSize(SIDE_WIDTH - 4, ITEM_HEIGHT));
    it->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    Qt::ItemFlags flags = Qt::ItemIsSelectable | Qt::ItemIsEnabled;
    if (closable) {
        flags |= Qt::ItemIsEditable;  // переименование двойным кликом
        it->setData(ROLE_CLOSABLE, true);
    }
    it->setFlags(flags);

    list->fitItemsToViewport(); // ширина элементов под viewport (не под полосу прокрутки)
    list->viewport()->update(); // перерисовать крестики

    int row = list->row(it);
    if (list->currentRow() < 0)
        list->setCurrentRow(row);
    return row;
}

void CSideTabs::closePage(QWidget* page) {
    int row = stack->indexOf(page);
    if (page == NULL || row < 0)
        return;

    QWidget* removed = stack->widget(row);
    stack->removeWidget(removed);
    delete list->item(row);   // QListWidgetItem удаляет себя из списка
    removed->deleteLater();

    emit pageClosed(removed);
}

void CSideTabs::onCloseRequested(int row) {
    if (row >= 0 && row < stack->count())
        closePage(stack->widget(row));
}

void CSideTabs::onCurrentRowChanged(int row) {
    if (row >= 0)
        stack->setCurrentIndex(row);
    emit currentChanged(row);
}

void CSideTabs::onItemChanged(QListWidgetItem* item) {
    if (!item)
        return;
    QString title = item->text().trimmed();
    if (title.isEmpty())
        title = tr("Канал");
    item->setText(title);

    QWidget* page = stack->widget(list->row(item));
    if (page)
        emit renamed(page);
}

QWidget* CSideTabs::page(int row) const {
    return stack->widget(row);
}

int CSideTabs::indexOf(QWidget* page) const {
    return stack->indexOf(page);
}

int CSideTabs::count() const {
    return stack->count();
}

int CSideTabs::currentIndex() const {
    return stack->currentIndex();
}

void CSideTabs::setCurrentIndex(int row) {
    if (row >= 0 && row < stack->count())
        list->setCurrentRow(row);
}

QString CSideTabs::pageTitle(int row) const {
    QListWidgetItem* it = list->item(row);
    return it ? it->text() : QString();
}

void CSideTabs::setPageTitle(int row, const QString& title) {
    QListWidgetItem* it = list->item(row);
    if (it)
        it->setText(title);
}
