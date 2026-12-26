#include "clockwidget.h"

#include <QPainter>
#include <QRadialGradient>
#include <QTimer>
#include <QtMath>

ClockWidget::ClockWidget(QWidget *parent)
    : QWidget(parent)
    , m_accent(0x4f, 0x9d, 0xff)
    , m_now(QTime::currentTime())
{
    setMinimumSize(280, 280);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    // 40ms 刷新一次 -> 秒针连续转动，而不是一格格跳
    m_timer = new QTimer(this);
    m_timer->setInterval(40);
    connect(m_timer, &QTimer::timeout, this, [this]() {
        m_now = QTime::currentTime();
        m_ms = m_now.msec();
        update();                       // 触发 paintEvent
    });
    m_timer->start();
}

void ClockWidget::setAccent(const QColor &color)
{
    m_accent = color;
    update();
}

void ClockWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);

    const qreal R = qMin(width(), height()) / 2.0 - 6.0;
    if (R <= 10)
        return;
    p.translate(width() / 2.0, height() / 2.0);

    // ---- 底盘：径向渐变 ----
    QRadialGradient glow(0, 0, R * 1.2);
    glow.setColorAt(0.00, QColor(0x2c, 0x35, 0x47));
    glow.setColorAt(0.70, QColor(0x1a, 0x20, 0x2c));
    glow.setColorAt(1.00, QColor(0x11, 0x15, 0x1c));
    p.setPen(Qt::NoPen);
    p.setBrush(glow);
    p.drawEllipse(QPointF(0, 0), R, R);

    // ---- 外圈双层描边 ----
    p.setBrush(Qt::NoBrush);
    QColor halo = m_accent;
    halo.setAlpha(60);
    p.setPen(QPen(halo, 9));
    p.drawEllipse(QPointF(0, 0), R - 6, R - 6);
    p.setPen(QPen(m_accent, 2));
    p.drawEllipse(QPointF(0, 0), R - 13, R - 13);

    // ---- 60 格刻度，整点加长加亮 ----
    for (int i = 0; i < 60; ++i) {
        const bool major = (i % 5 == 0);
        const qreal len = major ? R * 0.075 : R * 0.032;
        p.save();
        p.rotate(i * 6.0);
        p.setPen(QPen(major ? QColor(0xe2, 0xe9, 0xf5) : QColor(0x74, 0x80, 0x94),
                      major ? 2.6 : 1.2, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(0, -R + 18), QPointF(0, -R + 18 + len));
        p.restore();
    }

    // ---- 12 / 3 / 6 / 9 数字 ----
    QFont nf = font();
    nf.setPointSizeF(qMax(9.0, R * 0.115));
    nf.setBold(true);
    p.setFont(nf);
    p.setPen(QColor(0xea, 0xef, 0xf8));
    const qreal nr = R * 0.70;
    const qreal bw = R * 0.24;
    const struct { qreal x; qreal y; const char *t; } marks[] = {
        { 0.0,  -1.0,  "12" },
        { 1.0,   0.0,  "3"  },
        { 0.0,   1.0,  "6"  },
        { -1.0,  0.0,  "9"  }
    };
    for (const auto &m : marks) {
        const QRectF box(m.x * nr - bw / 2, m.y * nr - bw / 2, bw, bw);
        p.drawText(box, Qt::AlignCenter, QString::fromLatin1(m.t));
    }

    // ---- 指针角度换算 ----
    const qreal secF  = m_now.second() + m_ms / 1000.0;
    const qreal minF  = m_now.minute() + secF / 60.0;
    const qreal hourF = (m_now.hour() % 12) + minF / 60.0;

    auto tip = [](qreal value, qreal unit, qreal len) {
        const qreal a = qDegreesToRadians(value * unit);
        return QPointF(len * qSin(a), -len * qCos(a));
    };

    // 时针
    p.setPen(QPen(QColor(0xec, 0xf1, 0xfa), qMax(5.0, R * 0.035), Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(0, 0), tip(hourF, 30.0, R * 0.50));

    // 分针
    p.setPen(QPen(QColor(0xec, 0xf1, 0xfa), qMax(3.0, R * 0.022), Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(0, 0), tip(minF, 6.0, R * 0.72));

    // 秒针（带尾巴）
    const QColor secColor(0xff, 0x8a, 0x5c);
    p.setPen(QPen(secColor, qMax(1.4, R * 0.010), Qt::SolidLine, Qt::RoundCap));
    p.drawLine(tip(secF + 30.0, 6.0, R * 0.16), tip(secF, 6.0, R * 0.86));

    // 中心轴
    p.setPen(Qt::NoPen);
    p.setBrush(secColor);
    p.drawEllipse(QPointF(0, 0), qMax(4.0, R * 0.030), qMax(4.0, R * 0.030));
    p.setBrush(QColor(0x1a, 0x20, 0x2c));
    p.drawEllipse(QPointF(0, 0), qMax(2.0, R * 0.014), qMax(2.0, R * 0.014));

    // ---- 底部数字时间 ----
    QFont df = font();
    df.setPointSizeF(qMax(8.0, R * 0.075));
    df.setFamily("DejaVu Sans Mono");
    p.setFont(df);
    p.setPen(QColor(0x8a, 0x93, 0xa6));
    const QRectF tbox(-R * 0.9, R * 0.38, R * 1.8, R * 0.2);
    p.drawText(tbox, Qt::AlignCenter, m_now.toString("HH:mm:ss"));
}
