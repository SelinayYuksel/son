#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "qlabel.h"
#include "imu.h"
#include <QMainWindow>
#include <QEnterEvent>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MyGLWidget;
class RgbSelectionWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    void setBalloonColorSelection(int red, int green, int blue);
    void setImuData(float roll, float pitch, float yaw);
    void setGpsData(double latitude, double longitude, double altitude);
protected:
    void keyPressEvent(QKeyEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;

private:
    Imu *imu;
    Ui::MainWindow *ui;
    MyGLWidget *glWidget = nullptr;
    void updateCameraHole();
    RgbSelectionWidget *rgbPanel = nullptr;
    QLabel *imuRollValueLabel = nullptr;
    QLabel *imuPitchValueLabel = nullptr;
    QLabel *imuYawValueLabel = nullptr;

    QLabel *gpsLatitudeValueLabel = nullptr;
    QLabel *gpsLongitudeValueLabel = nullptr;
    QLabel *gpsAltitudeValueLabel = nullptr;

    void setupImuGpsPanels();
};

#endif // MAINWINDOW_H
