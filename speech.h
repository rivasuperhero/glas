#pragma once
#include <QThread>
#include <atomic>
#include <tinyasr.h>

class Speech : public QThread {
    Q_OBJECT
    tinyasr_models *model = nullptr;
    std::atomic_bool stopping{false};
    QString language, path, context;
    QString decode();
    void run() override;
public:
    QString result, error;
    ~Speech() override;
    void begin(QString lang, QString file, QString hints);
    void stop() { stopping = true; }
signals:
    void preview(QString text);
    void level(int percent);
};
