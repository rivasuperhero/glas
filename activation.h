#pragma once
#include <QObject>

class Activation : public QObject {
    Q_OBJECT
public slots:
    void show() { emit requested(); }
signals:
    void requested();
};
