#ifndef SPLASH_H
#define SPLASH_H

#include <QWidget>

namespace Ui {
    class Splash;
    }

class Splash : public QWidget {
    Q_OBJECT

public:
    explicit Splash(QWidget *parent = 0);
    ~Splash();

    bool step();
protected:
    void showEvent(QShowEvent* e); // растянуть на всё окно при показе

private:
    Ui::Splash *ui;
};

#endif // SPLASH_H
