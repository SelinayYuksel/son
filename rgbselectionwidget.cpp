#include "rgbselectionwidget.h"

#include <QPainter>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QFont>
#include <QtGlobal>

ColorIndicator::ColorIndicator(const QString &title,
                               const QColor &baseColor,
                               QWidget *parent)
    : QWidget(parent),
    m_title(title),
    m_baseColor(baseColor)
{
    setMinimumSize(130, 180);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void ColorIndicator::setActive(bool active)
{
    m_active = active;
    update();
}

void ColorIndicator::drawSoftGlow(QPainter &painter,
                                  const QRectF &rect,
                                  const QColor &color,
                                  int radius,
                                  int layers,
                                  int maxAlpha)
{
    for (int i = layers; i >= 1; --i) {
        QColor glow = color;
        glow.setAlpha(maxAlpha * i / layers);

        QPen pen(glow);
        pen.setWidth(i * 2);

        painter.setPen(pen);
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(rect, radius, radius);
    }
}

void ColorIndicator::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    painter.fillRect(rect(), QColor(0, 0, 0, 0));

    QColor activeColor = m_baseColor;

    QColor passiveColor(
        qMax(20, m_baseColor.red() / 3),
        qMax(20, m_baseColor.green() / 3),
        qMax(20, m_baseColor.blue() / 3)
        );

    // Başlık
    QFont titleFont("Segoe UI", 12, QFont::Bold);
    painter.setFont(titleFont);

    QColor titleColor = m_active ? activeColor.lighter(145)
                                 : passiveColor.lighter(145);

    painter.setPen(titleColor);
    painter.drawText(QRectF(0, 4, width(), 28),
                     Qt::AlignCenter,
                     m_title);

    // Dış ve iç kutu ölçüleri
    QRectF outerRect(width() / 2.0 - 48, 45, 96, 96);
    QRectF innerRect = outerRect.adjusted(20, 20, -20, -20);

    if (m_active) {
        /*
         * Seçili renkte ana parlama kendi renginden gelir.
         * Beyaz sadece çok hafif kenar ışığıdır.
         */
        drawSoftGlow(painter, outerRect, activeColor, 20, 15, 85);
        drawSoftGlow(painter, outerRect, activeColor.lighter(135), 20, 8, 45);

        // Beyazlığı çok düşük tuttuk
        drawSoftGlow(painter, outerRect, QColor(255, 255, 255), 20, 2, 8);

        // İç kare daha parlak yansın
        drawSoftGlow(painter, innerRect, activeColor, 14, 16, 105);
        drawSoftGlow(painter, innerRect, activeColor.lighter(140), 14, 8, 65);
        drawSoftGlow(painter, innerRect, QColor(255, 255, 255), 14, 2, 8);
    } else {
        /*
         * Pasif durumda herkes kendi renginde soluk kalır.
         * Blue pasifse mavi, red pasifse kırmızı, green pasifse yeşil kalır.
         */
        drawSoftGlow(painter, outerRect, passiveColor, 20, 2, 14);
    }

    // Dış kutu arka planı
    QLinearGradient outerBg(outerRect.topLeft(), outerRect.bottomRight());
    outerBg.setColorAt(0.0, QColor(18, 26, 34));
    outerBg.setColorAt(1.0, QColor(8, 13, 19));

    painter.setBrush(outerBg);
    painter.setPen(Qt::NoPen);
    painter.drawRoundedRect(outerRect, 20, 20);

    // Dış border
    if (m_active) {
        QColor borderColor = activeColor.lighter(145);
        painter.setPen(QPen(borderColor, 2));
    } else {
        QColor passiveBorder = passiveColor.lighter(160);
        passiveBorder.setAlpha(120);
        painter.setPen(QPen(passiveBorder, 1));
    }

    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(outerRect, 20, 20);

    // İç kare dolgusu
    if (m_active) {
        QRadialGradient innerGradient(innerRect.center(),
                                      innerRect.width() * 0.95);

        innerGradient.setColorAt(0.0, activeColor.lighter(170));
        innerGradient.setColorAt(0.28, activeColor.lighter(135));
        innerGradient.setColorAt(0.70, activeColor);
        innerGradient.setColorAt(1.0, activeColor.darker(145));

        painter.setBrush(innerGradient);
    } else {
        QLinearGradient passiveGradient(innerRect.topLeft(),
                                        innerRect.bottomRight());

        passiveGradient.setColorAt(0.0, passiveColor.lighter(125));
        passiveGradient.setColorAt(1.0, passiveColor.darker(160));

        painter.setBrush(passiveGradient);
    }

    painter.setPen(Qt::NoPen);
    painter.drawRoundedRect(innerRect, 14, 14);

    // İç kare border
    if (m_active) {
        QColor innerBorder = activeColor.lighter(175);
        painter.setPen(QPen(innerBorder, 2));
    } else {
        QColor passiveInnerBorder = passiveColor.lighter(170);
        passiveInnerBorder.setAlpha(100);
        painter.setPen(QPen(passiveInnerBorder, 1));
    }

    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(innerRect, 14, 14);

    // Seçiliyse çok hafif üst ışık
    if (m_active) {
        QLinearGradient topLight(innerRect.topLeft(),
                                 innerRect.bottomLeft());

        topLight.setColorAt(0.0, QColor(255, 255, 255, 16));
        topLight.setColorAt(0.35, QColor(255, 255, 255, 5));
        topLight.setColorAt(1.0, QColor(255, 255, 255, 0));

        painter.setBrush(topLight);
        painter.setPen(Qt::NoPen);
        painter.drawRoundedRect(innerRect.adjusted(2, 2, -2, -2), 12, 12);
    }

    // Durum yazısı
    QRectF statusRect(width() / 2.0 - 55, 150, 110, 26);

    painter.setBrush(QColor(9, 14, 20, 210));
    painter.setPen(QPen(QColor(255, 255, 255, 25), 1));
    painter.drawRoundedRect(statusRect, 8, 8);

    QFont statusFont("Segoe UI", 8, QFont::Bold);
    painter.setFont(statusFont);

    QString statusText = m_active ? "SELECTED" : "PASSIVE";

    QColor statusColor = m_active ? activeColor.lighter(145)
                                  : passiveColor.lighter(145);

    painter.setPen(statusColor);
    painter.drawText(statusRect, Qt::AlignCenter, statusText);
}

// =====================================================
// RGB SELECTION WIDGET
// =====================================================

RgbSelectionWidget::RgbSelectionWidget(QWidget *parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_TranslucentBackground);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(12, 10, 12, 10);
    mainLayout->setSpacing(8);

    QLabel *title = new QLabel("SEÇİLEN BALON", this);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet(
        "QLabel {"
        "color: #F4F6F5;"
        "font-family: 'Segoe UI';"
        "font-size: 18px;"
        "font-weight: 800;"
        "letter-spacing: 1px;"
        "background-color: rgba(20, 28, 35, 170);"
        "border: 1px solid rgba(224, 122, 47, 120);"
        "border-radius: 8px;"
        "padding: 6px;"
        "}"
        );

    mainLayout->addWidget(title);

    QHBoxLayout *row = new QHBoxLayout();
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(14);

    redIndicator = new ColorIndicator("RED", QColor(255, 35, 45), this);
    greenIndicator = new ColorIndicator("GREEN", QColor(65, 255, 90), this);
    blueIndicator = new ColorIndicator("BLUE", QColor(45, 145, 255), this);

    row->addWidget(redIndicator);
    row->addWidget(greenIndicator);
    row->addWidget(blueIndicator);

    mainLayout->addLayout(row);

    // Demo başlangıç: RED seçili
    setMatrix(1, 0, 0);
}

void RgbSelectionWidget::setMatrix(int red, int green, int blue)
{
    redIndicator->setActive(red == 1);
    greenIndicator->setActive(green == 1);
    blueIndicator->setActive(blue == 1);
}
