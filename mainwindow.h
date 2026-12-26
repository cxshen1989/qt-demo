#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class ClockWidget;
class TaskModel;
class QTableView;
class QSlider;
class QLabel;
class QTimer;
class QWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void addTask();
    void removeCurrent();
    void toggleCurrent();
    void onTick();

private:
    QWidget *buildSidePanel();

    ClockWidget *m_clock = nullptr;
    TaskModel   *m_model = nullptr;
    QTableView  *m_view  = nullptr;
    QSlider     *m_speed = nullptr;
    QLabel      *m_hint  = nullptr;
    QTimer      *m_timer = nullptr;
    int          m_seq   = 0;
};

#endif // MAINWINDOW_H
