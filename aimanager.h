#ifndef AIMANAGER_H
#define AIMANAGER_H

#include <QObject>
#include <QTimer>
#include <QRect>
#include <QColor>

#include "AIClass.hpp"

class AIManager : public QObject
{
    Q_OBJECT   // 🔥 ÇOK KRİTİK

public:
    explicit AIManager(QObject* parent = nullptr);

    void init();
    void start();

    void startRecording();
    void stopRecording();

signals:
    void newFrameData(QRect box, QColor color);

private:
    AIClass * ai;
    QTimer* timer;

    int camW = 1920;
    int camH = 1080;
};

#endif
