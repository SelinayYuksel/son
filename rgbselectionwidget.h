#ifndef RGBSELECTIONWIDGET_H
#define RGBSELECTIONWIDGET_H

#include <QWidget>
#include <QColor>

class ColorIndicator : public QWidget
{
public:
    explicit ColorIndicator(const QString &title,
                            const QColor &baseColor,
                            QWidget *parent = nullptr);

    void setActive(bool active);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString m_title;
    QColor m_baseColor;
    bool m_active = false;

    void drawSoftGlow(QPainter &painter,
                      const QRectF &rect,
                      const QColor &color,
                      int radius,
                      int layers,
                      int maxAlpha);
};

class RgbSelectionWidget : public QWidget
{
public:
    explicit RgbSelectionWidget(QWidget *parent = nullptr);

    void setMatrix(int red, int green, int blue);

private:
    ColorIndicator *redIndicator = nullptr;
    ColorIndicator *greenIndicator = nullptr;
    ColorIndicator *blueIndicator = nullptr;
};

#endif
