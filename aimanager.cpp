#include "aimanager.h"
#include <QTimer>
#include "aimanager.h"

#include <thread>      // 🔥 thread hatası fix
#include <QDebug>

AIManager::AIManager(QObject* parent)
    : QObject(parent)
{
}

void AIManager::init()
{
    ai = new AIClass
        "ds_config.txt",
        "model.pt",
        16000,
        8
        );

    timer = new QTimer(this);

    connect(timer, &QTimer::timeout, this, [=]() {

        auto colors = ai->get_current_targets_color();
        auto loc    = ai->get_current_target_loc();

        if (loc.size() < 6) return;

        float cx = loc[0];
        float cy = loc[1];
        float w  = loc[2];
        float h  = loc[3];

        // SCALE (ÇOK ÖNEMLİ)
        float scaleX = 1200.0 / camW;
        float scaleY = 800.0 / camH;

        cx *= scaleX;
        cy *= scaleY;
        w  *= scaleX;
        h  *= scaleY;

        QRect box(cx - w/2, cy - h/2, w, h);

        QColor color = Qt::white;

        if (colors[0]) color = Qt::red;
        else if (colors[1]) color = Qt::green;
        else if (colors[2]) color = Qt::blue;

        emit newFrameData(box, color);
    });
}
void AIManager::start()
{
    std::thread([&]() {
        ai->run_deepstream();
    }).detach();

    timer->start(30);
}
void AIManager::startRecording()
{
    ai->start_recording();
}

void AIManager::stopRecording()
{
    ai->stop_recording();
}
