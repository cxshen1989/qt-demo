#ifndef CLOCKWIDGET_H
#define CLOCKWIDGET_H

#include <QWidget>
#include <QColor>
#include <QTime>

class QTimer;

/**
 * 纯 QPainter 自绘的模拟时钟：
 * - 40ms 定时器驱动，秒针平滑走位（非跳秒）
 * - 支持主题色切换、抗锯齿、径向渐变底盘
 */
class ClockWidget : public QWidget
{
    Q_OBJECT
public:
    explicit ClockWidget(QWidget *parent = nullptr);

    void setAccent(const QColor &color);
    QColor accent() const { return m_accent; }

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QColor  m_accent;
    QTime   m_now;
    int     m_ms = 0;
    QTimer *m_timer = nullptr;
};

#endif // CLOCKWIDGET_H
