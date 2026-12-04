#ifndef SIDETABS_H
#define SIDETABS_H

#include <QWidget>
#include <QListWidget>
#include <QStackedWidget>
#include <QToolButton>

// Список вкладок с кнопкой закрытия у закрываемых элементов.
// Вынесен отдельно, чтобы не смешивать отрисовку и логику панели.
class CNavList : public QListWidget {
    Q_OBJECT

public:
    explicit CNavList(QWidget* parent = NULL);
    void fitItemsToViewport(); // ширина элементов = ширине viewport без полосы прокрутки

signals:
    void closeRequested(int row);

protected:
    void mousePressEvent(QMouseEvent* e);
    void paintEvent(QPaintEvent* e);
    void resizeEvent(QResizeEvent* e);

private:
    QRect closeButtonRect(const QRect& itemRect) const;
    bool isClosable(const QModelIndex& index) const;
};

// Вертикальная панель вкладок: список страниц слева + стек страниц справа.
// Неограниченное количество вкладок, кнопка «+», закрытие крестиком,
// переименование двойным кликом (только для закрываемых вкладок).
class CSideTabs : public QWidget {
    Q_OBJECT

public:
    explicit CSideTabs(QWidget* parent = NULL);

    int addPage(QWidget* page, const QString& title,
                const QIcon& icon = QIcon(), bool closable = false);
    void closePage(QWidget* page);      // страница удаляется (deleteLater)
    QWidget* page(int row) const;
    int indexOf(QWidget* page) const;
    int count() const;
    int currentIndex() const;
    void setCurrentIndex(int row);
    QString pageTitle(int row) const;
    void setPageTitle(int row, const QString& title);

signals:
    void currentChanged(int row);
    void pageClosed(QWidget* page);
    void renamed(QWidget* page);
    void plusClicked();

private slots:
    void onCurrentRowChanged(int row);
    void onCloseRequested(int row);
    void onItemChanged(QListWidgetItem* item);

private:
    CNavList* list;
    QStackedWidget* stack;
    QToolButton* bnPlus;
};

#endif // SIDETABS_H
