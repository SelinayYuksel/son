#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "myglwidget.h"
#include "rgbselectionwidget.h"
#include <QGridLayout>
#include <QDir>
#include <QCoreApplication>
#include <QDebug>
#include <QFileInfo>
#include <QFrame>
#include <QList>
#include <QColor>
#include <QGraphicsDropShadowEffect>
#include <QTimer>

#include <QFormLayout>
#include <QLabel>
#include <QMetaObject>
#include <QThread>

#include <QRegion>
#include <QTimer>
#include <QResizeEvent>
#include <QShowEvent>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , glWidget(nullptr)
{

    ui->setupUi(this);

    imu = new Imu();

    // doğru portu yaz
    imu->start("/dev/ttyUSB0");

    // 🔥 VERİYİ BAĞLA
    imu->onNavData([=](NavData data) {

        setImuData(data.roll, data.pitch, data.yaw);

        if (data.gnssValid) {
            setGpsData(data.lat, data.lon, data.alt);
        }

    });




    // //ANA LAYOUT TEMİZ DÜZEN
    //             Sol: Kamera + Log
    //                       Sağ: 3D Model + IMU GPS
    //     ========================================================= */

          /* Kamera label kesin 1200x800 */
    /* =========================
   SABİT KAMERA ALANI
   ========================= */

        // Kamera görüntüsü kesin 1200x800
        ui->cameraLabel->setFixedSize(1200, 800);
        ui->cameraLabel->setAlignment(Qt::AlignCenter);
        ui->cameraLabel->setAttribute(Qt::WA_TranslucentBackground);
        ui->cameraLabel->setStyleSheet("background: transparent;");
        ui->cameraLabel->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

        // Kamera frame, başlık + içerik için sabit
        ui->cameraFrame->setFixedSize(1240, 870);
        ui->cameraFrame->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

        // Log, kamera genişliğiyle aynı olacak
        ui->logFrame->setFixedWidth(1240);
        ui->logFrame->setMinimumHeight(110);
        ui->logFrame->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);


        /* =========================
       SAĞ TARAF
       3D MODEL ve IMU GPS yarı yarıya
       ========================= */

        ui->glFrame->setMinimumSize(420, 420);
        ui->glFrame->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

        ui->dataFrame->setMinimumSize(420, 420);
        ui->dataFrame->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);


    /* Eğer centralwidget üzerinde eski layout varsa temizle */
    QLayout *oldLayout = ui->centralwidget->layout();
    if (oldLayout) {
        QLayoutItem *item;
        while ((item = oldLayout->takeAt(0)) != nullptr) {
            delete item;
        }
        delete oldLayout;
    }


    /* =========================
   SOL KOLON
   Kamera sabit, altında log
   ========================= */

    QVBoxLayout *leftColumnLayout = new QVBoxLayout;
    leftColumnLayout->setContentsMargins(0, 0, 0, 0);
    leftColumnLayout->setSpacing(12);

    leftColumnLayout->addWidget(ui->cameraFrame, 0, Qt::AlignTop);
    leftColumnLayout->addWidget(ui->logFrame, 1);


    /* =========================
   SAĞ KOLON
   3D Model ve IMU GPS yarı yarıya
   ========================= */

    QVBoxLayout *rightColumnLayout = new QVBoxLayout;
    rightColumnLayout->setContentsMargins(0, 0, 0, 0);
    rightColumnLayout->setSpacing(12);

    rightColumnLayout->addWidget(ui->glFrame, 1);
    rightColumnLayout->addWidget(ui->dataFrame, 1);


    /* =========================
   ANA LAYOUT
   Sol sabit, sağ kalan alan
   ========================= */

    QHBoxLayout *mainLayout = new QHBoxLayout;
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(12);

    // Sol kolon sabit kalır
    mainLayout->addLayout(leftColumnLayout, 0);

    // Sağ kolon kalan genişliği alır
    mainLayout->addLayout(rightColumnLayout, 1);

    ui->centralwidget->setLayout(mainLayout);

    setupImuGpsPanels();

    setImuData(2.45f, -1.30f, 45.60f);
    setGpsData(37.764827, 30.556585, 1050.0);

    ui->imuFrame->setMinimumHeight(200);
    ui->gpsFrame->setMinimumHeight(200);
    ui->colorFrame->setMinimumHeight(200);

    ui->imuFrame->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    ui->gpsFrame->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    ui->colorFrame->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    // dataContentFrame içindeki mevcut layout'u yakala
    QVBoxLayout *dataLayout = qobject_cast<QVBoxLayout*>(ui->dataContentFrame->layout());

    if (dataLayout) {
        dataLayout->setContentsMargins(8, 8, 8, 8);
        dataLayout->setSpacing(10);

        // Widget bazlı stretch vermek index'e göre daha güvenli
        dataLayout->setStretchFactor(ui->imuFrame, 2);
        dataLayout->setStretchFactor(ui->gpsFrame, 2);
        dataLayout->setStretchFactor(ui->colorFrame, 5);
    }

    QVBoxLayout *colorLayout = new QVBoxLayout(ui->colorFrame);
    colorLayout->setContentsMargins(8, 8, 8, 8);
    colorLayout->setSpacing(0);

    rgbPanel = new RgbSelectionWidget(ui->colorFrame);
    colorLayout->addWidget(rgbPanel);

    // Demo test: sadece kırmızı seçili
    setBalloonColorSelection(1, 0, 0);

    QFont titleFont("Segoe UI", 16, QFont::Bold);
    ui->cameraTitleLabel->setFont(titleFont);
    ui->glTitleLabel->setFont(titleFont);
    ui->logTitleLabel->setFont(titleFont);
    ui->dataTitleLabel->setFont(titleFont);




    this->setStyleSheet(R"(

/* =========================
   GENEL ARKA PLAN
   ========================= */
QMainWindow,
QWidget#centralwidget {
    background-color: #3F4644;
    color: #F4F6F5;
    font-family: "Segoe UI";
}

/* =========================
   ANA FRAME'LER
   ========================= */
QFrame#cameraFrame {
    background-color: rgba(86, 94, 92, 80);
    border: 1px solid rgba(224, 122, 47, 110);
    border-radius: 16px;
}
QFrame#glFrame,
QFrame#logFrame,
QFrame#dataFrame {
    background-color: #565E5C;
    border: 1px solid rgba(224, 122, 47, 110);
    border-radius: 16px;
}

QFrame#cameraContentFrame {
    background-color: transparent;
    border: 1px solid rgba(255, 255, 255, 25);
    border-radius: 12px;
}

QLabel#cameraLabel {
    background-color: transparent;
    color: #F4F6F5;
    border: none;
    qproperty-alignment: AlignCenter;
    font-size: 16px;
}

/* =========================
   HEADER FRAME'LER
   ========================= */
QFrame#cameraHeaderFrame,
QFrame#glHeaderFrame,
QFrame#logHeaderFrame,
QFrame#dataHeaderFrame {
    background-color: transparent;
    border: none;
    border-bottom: 1px solid rgba(224, 122, 47, 90);
}

/* =========================
   TÜM İÇ ALANLAR
   Daha açık gri
   ========================= */

QFrame#dataContentFrame,
QWidget#modelWidget,
QTextEdit#logTextEdit,
QFrame#glPlaceholder,
QLabel#glPlaceholder {
    background-color: #8A918F;
    border: 1px solid rgba(255, 255, 255, 30);
    border-radius: 12px;
}

/* =========================
   CAMERA LABEL
   Transparan
   ========================= */
QLabel#cameraLabel {
    background-color: transparent;
    color: #F4F6F5;
    border: none;
    qproperty-alignment: AlignCenter;
    font-size: 16px;
}

/* =========================
   OPENGL / MODEL ALANI
   ========================= */
QOpenGLWidget,
MyGLWidget {
    background-color: #485156;
    border: none;
}

/* =========================
   LOG
   ========================= */
QTextEdit#logTextEdit {
    color: #F4F6F5;
    padding: 10px;
    font-size: 14px;
}

/* =========================
   HOVER
   ========================= */
QFrame#imuFrame:hover,
QFrame#gpsFrame:hover,
QFrame#colorFrame:hover {
    background-color: #939A98;
    border: 1px solid rgba(224, 122, 47, 95);
}

/* =========================
   LABEL
   ========================= */
QLabel {
    color: #F1F4F3;
    background-color: transparent;
}


/* =========================
   BAŞLIKLAR
   ========================= */
QLabel#cameraTitleLabel,
QLabel#glTitleLabel,
QLabel#logTitleLabel,
QLabel#dataTitleLabel {
    color: #FFFFFF;
    font-size: 22px;
    font-weight: 700;
    letter-spacing: 2px;
    background-color: transparent;
    border-left: 3px solid #E07A2F;
    padding-left: 12px;
}

/* =========================
   BUTON
   ========================= */
QPushButton {
    background-color: #66706D;
    color: #FFFFFF;
    border: 1px solid rgba(224, 122, 47, 110);
    border-radius: 10px;
    padding: 8px 14px;
    font-size: 14px;
}

QPushButton:hover {
    background-color: #7D8683;
    border: 1px solid rgba(224, 122, 47, 160);
}

QPushButton:pressed {
    background-color: #555D5B;
}

/* =========================
   SCROLLBAR
   ========================= */
QScrollBar:vertical {
    background: #4A514F;
    width: 10px;
    border-radius: 5px;
}

QScrollBar::handle:vertical {
    background: #8A918F;
    border-radius: 5px;
}

QScrollBar::handle:vertical:hover {
    background: #9AA29F;
}

QScrollBar::add-line:vertical,
QScrollBar::sub-line:vertical {
    height: 0px;
}

QLabel#sectionTitleLabel {
    color: #FFFFFF;
    font-size: 15px;
    font-weight: 800;
    letter-spacing: 1px;
    padding-left: 4px;
    padding-bottom: 8px;
    border-bottom: 1px solid rgba(255, 122, 26, 150);
    background-color: transparent;
}

QFrame#imuFrame QLabel,
QFrame#gpsFrame QLabel {
    color: #F4F6F5;
    font-size: 18px;
    background-color: transparent;
}

QFrame#imuFrame QLabel:last-child,
QFrame#gpsFrame QLabel:last-child {
    color: #FFFFFF;
    font-weight: 600;
}

QLabel#dataNameLabel {
    color: #F0F4F2;
    font-size: 16px;
    font-weight: 500;
    background-color: transparent;
}

QLabel#dataValueLabel {
    color: #FFFFFF;
    font-size: 16px;
    font-weight: 700;
    background-color: transparent;
    qproperty-alignment: AlignRight;
}
QFrame#imuFrame,
QFrame#gpsFrame,
QFrame#colorFrame {
    background-color: rgba(245, 248, 246, 28);
    border: 1px solid rgba(255, 255, 255, 55);
    border-radius: 10px;
}

QFrame#cameraContentFrame {
    background-color: transparent;
    border: none;
    border-radius: 0px;
}

QLabel#cameraLabel {
    background-color: transparent;
    border: none;
    color: transparent;
}
)");


    glWidget = ui->modelWidget;
    glWidget->setFocusPolicy(Qt::StrongFocus);

    QString basePath = QCoreApplication::applicationDirPath();
    QString projectPath = QDir(basePath).absoluteFilePath("../../");
    QString modelPath = QDir(projectPath).absoluteFilePath("models");
    QString turretPath = QDir(modelPath).absoluteFilePath("/home/selinay/Downloads/models1/models/untitled.gltf");

    qDebug() << "turretPath =" << turretPath;
    qDebug() << "var mı =" << QFileInfo::exists(turretPath);

    if (!glWidget->loadModel(turretPath))
    {
        qDebug() << "Model yüklenemedi.";
    }



    glWidget->activateWindow();
    glWidget->setFocus();
      this->showFullScreen();
    QTimer::singleShot(100, this, &MainWindow::updateCameraHole);




}
void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) {
        this->showNormal();
        return;
    }

    if (event->key() == Qt::Key_F11) {
        if (this->isFullScreen())
            this->showNormal();
        else
            this->showFullScreen();

        return;
    }

    QMainWindow::keyPressEvent(event);
}
void MainWindow::updateCameraHole()
{
    if (!ui || !ui->cameraLabel)
        return;

    // Pencerenin tamamı görünen alan
    QRegion visibleRegion(this->rect());

    // 1200x800 olan cameraLabel alanını MainWindow koordinatına çevir
    QRect cameraRect(
        ui->cameraLabel->mapTo(this, QPoint(0, 0)),
        ui->cameraLabel->size()
        );

    // Kamera alanını pencereden çıkar
    visibleRegion = visibleRegion.subtracted(QRegion(cameraRect));

    // Maskeyi uygula
    this->setMask(visibleRegion);
}
void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    QTimer::singleShot(0, this, &MainWindow::updateCameraHole);
}

void MainWindow::showEvent(QShowEvent *event)
{
    QMainWindow::showEvent(event);
    QTimer::singleShot(0, this, &MainWindow::updateCameraHole);
}

void MainWindow::setBalloonColorSelection(int red, int green, int blue)
{
    if (!rgbPanel)
        return;

    rgbPanel->setMatrix(red, green, blue);
}

void MainWindow::setupImuGpsPanels()
{
    // IMU frame içindeki eski layout varsa temizle
    if (ui->imuFrame->layout()) {
        QLayout *oldLayout = ui->imuFrame->layout();
        QLayoutItem *item;

        while ((item = oldLayout->takeAt(0)) != nullptr) {
            if (item->widget())
                item->widget()->deleteLater();

            delete item;
        }

        delete oldLayout;
    }

    // GPS frame içindeki eski layout varsa temizle
    if (ui->gpsFrame->layout()) {
        QLayout *oldLayout = ui->gpsFrame->layout();
        QLayoutItem *item;

        while ((item = oldLayout->takeAt(0)) != nullptr) {
            if (item->widget())
                item->widget()->deleteLater();

            delete item;
        }

        delete oldLayout;
    }

    auto createNameLabel = [](const QString &text) {
        QLabel *label = new QLabel(text);
        label->setStyleSheet(
            "QLabel {"
            "color: #E8ECEA;"
            "font-size: 14px;"
            "font-weight: 600;"
            "background: transparent;"
            "}"
            );
        return label;
    };

    auto createValueLabel = [](const QString &text) {
        QLabel *label = new QLabel(text);
        label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        label->setStyleSheet(
            "QLabel {"
            "color: #FFFFFF;"
            "font-size: 15px;"
            "font-weight: 800;"
            "background: rgba(20, 28, 32, 90);"
            "border: 1px solid rgba(255, 255, 255, 35);"
            "border-radius: 6px;"
            "padding: 4px 8px;"
            "}"
            );
        return label;
    };
    // =========================
    // IMU PANEL
    // =========================
    QFormLayout *imuLayout = new QFormLayout(ui->imuFrame);
    imuLayout->setContentsMargins(12, 10, 12, 10);
    imuLayout->setSpacing(8);
    imuLayout->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    imuLayout->setFormAlignment(Qt::AlignVCenter);

    imuRollValueLabel = createValueLabel("0.00 °");
    imuPitchValueLabel = createValueLabel("0.00 °");
    imuYawValueLabel = createValueLabel("0.00 °");

    imuLayout->addRow(createNameLabel("ROLL"), imuRollValueLabel);
    imuLayout->addRow(createNameLabel("PITCH"), imuPitchValueLabel);
    imuLayout->addRow(createNameLabel("YAW"), imuYawValueLabel);

    // =========================
    // GPS PANEL
    // =========================
    QFormLayout *gpsLayout = new QFormLayout(ui->gpsFrame);
    gpsLayout->setContentsMargins(12, 10, 12, 10);
    gpsLayout->setSpacing(8);
    gpsLayout->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    gpsLayout->setFormAlignment(Qt::AlignVCenter);

    gpsLatitudeValueLabel = createValueLabel("0.000000");
    gpsLongitudeValueLabel = createValueLabel("0.000000");
    gpsAltitudeValueLabel = createValueLabel("0.00 m");

    gpsLayout->addRow(createNameLabel("LATITUDE"), gpsLatitudeValueLabel);
    gpsLayout->addRow(createNameLabel("LONGITUDE"), gpsLongitudeValueLabel);
    gpsLayout->addRow(createNameLabel("ALTITUDE"), gpsAltitudeValueLabel);
}



void MainWindow::setImuData(float roll, float pitch, float yaw)
{
    // Thread güvenliği
    if (QThread::currentThread() != this->thread()) {
        QMetaObject::invokeMethod(this, [=]() {
            setImuData(roll, pitch, yaw);
        }, Qt::QueuedConnection);
        return;
    }

    if (imuRollValueLabel)
        imuRollValueLabel->setText(QString("%1 °").arg(roll, 0, 'f', 2));

    if (imuPitchValueLabel)
        imuPitchValueLabel->setText(QString("%1 °").arg(pitch, 0, 'f', 2));

    if (imuYawValueLabel)
        imuYawValueLabel->setText(QString("%1 °").arg(yaw, 0, 'f', 2));

    // 🔥 3D MODEL GÜNCELLE
    if (ui->modelWidget)
        ui->modelWidget->setRotation(yaw, pitch);
}
void MainWindow::setGpsData(double latitude, double longitude, double altitude)
{
    if (QThread::currentThread() != this->thread()) {
        QMetaObject::invokeMethod(this, [=]() {
            setGpsData(latitude, longitude, altitude);
        }, Qt::QueuedConnection);
        return;
    }

    if (gpsLatitudeValueLabel)
        gpsLatitudeValueLabel->setText(QString::number(latitude, 'f', 6));

    if (gpsLongitudeValueLabel)
        gpsLongitudeValueLabel->setText(QString::number(longitude, 'f', 6));

    if (gpsAltitudeValueLabel)
        gpsAltitudeValueLabel->setText(QString("%1 m").arg(altitude, 0, 'f', 2));
}

MainWindow::~MainWindow()
{
    delete ui;
}
