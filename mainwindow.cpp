#include "mainwindow.h"
#include "clockwidget.h"
#include "taskmodel.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLinearGradient>
#include <QList>
#include <QPair>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QSlider>
#include <QStatusBar>
#include <QStyledItemDelegate>
#include <QTableView>
#include <QTime>
#include <QTimer>
#include <QVBoxLayout>

// ---------------------------------------------------------------
// 进度条 delegate：把 Progress 列画成圆角渐变进度条
// ---------------------------------------------------------------
class ProgressDelegate : public QStyledItemDelegate
{
public:
    explicit ProgressDelegate(QObject *parent = nullptr)
        : QStyledItemDelegate(parent) {}

    void paint(QPainter *p, const QStyleOptionViewItem &opt,
               const QModelIndex &idx) const override
    {
        if (idx.column() != TaskModel::Progress) {
            QStyledItemDelegate::paint(p, opt, idx);
            return;
        }

        p->save();
        p->setRenderHint(QPainter::Antialiasing, true);

        const int    value = idx.data(TaskModel::ProgressRole).toInt();
        const qreal  h     = qMax(8.0, opt.rect.height() * 0.34);
        QRectF bar(opt.rect.left() + 12,
                   opt.rect.center().y() - h / 2.0,
                   qMax(10.0, opt.rect.width() - 24.0),
                   h);

        p->setPen(Qt::NoPen);
        p->setBrush(QColor(0x2a, 0x32, 0x42));
        p->drawRoundedRect(bar, h / 2.0, h / 2.0);

        if (value > 0) {
            QRectF fill = bar;
            fill.setWidth(bar.width() * value / 100.0);
            QLinearGradient g(fill.topLeft(), fill.topRight());
            g.setColorAt(0.0, QColor(0x4f, 0x9d, 0xff));
            g.setColorAt(1.0, QColor(0x62, 0xd4, 0x9a));
            p->setBrush(g);
            p->drawRoundedRect(fill, h / 2.0, h / 2.0);
        }

        // 百分比文字加一圈深色描边，压在渐变条上也看得清
        QFont f = opt.font;
        f.setPointSizeF(qMax(7.5, f.pointSizeF() * 0.85));
        f.setBold(true);
        p->setFont(f);
        const QString txt = QString("%1%").arg(value);
        QPainterPath path;
        const QFontMetricsF fm(f);
        const QRectF tr = opt.rect;
        const qreal tw = fm.horizontalAdvance(txt);
        path.addText(tr.center().x() - tw / 2.0,
                     tr.center().y() + fm.capHeight() / 2.0 - fm.descent() / 4.0,
                     f, txt);
        p->setPen(QPen(QColor(0x0b, 0x0f, 0x16, 190), 2.4, Qt::SolidLine,
                       Qt::RoundCap, Qt::RoundJoin));
        p->setBrush(Qt::NoBrush);
        p->drawPath(path);
        p->setPen(Qt::NoPen);
        p->setBrush(QColor(0xf2, 0xf6, 0xfc));
        p->drawPath(path);

        p->restore();
    }

    QSize sizeHint(const QStyleOptionViewItem &opt, const QModelIndex &idx) const override
    {
        QSize s = QStyledItemDelegate::sizeHint(opt, idx);
        s.setHeight(qMax(s.height(), 38));
        return s;
    }
};

// ---------------------------------------------------------------

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("Qt + C++ 能力演示 · 自绘时钟 / Model-View 任务队列"));
    resize(1180, 700);

    m_model = new TaskModel(this);
    m_clock = new ClockWidget(this);

    auto *central = new QWidget(this);
    auto *root    = new QHBoxLayout(central);
    root->setContentsMargins(16, 16, 16, 16);
    root->setSpacing(16);
    root->addWidget(m_clock, 4);
    root->addWidget(buildSidePanel(), 5);
    setCentralWidget(central);

    m_timer = new QTimer(this);
    m_timer->setInterval(120);
    connect(m_timer, &QTimer::timeout, this, &MainWindow::onTick);
    m_timer->start();

    onTick();
    setStyleSheet(QStringLiteral(R"(
        QMainWindow, QWidget { background: #13171e; color: #e6ecf6; }
        QLabel { background: transparent; }
        QFrame#panel {
            background: #1a1f29;
            border: 1px solid #262d3a;
            border-radius: 14px;
        }
        QLabel#title { font-size: 15px; font-weight: 600; color: #eaf0fa; }
        QLabel#sub   { font-size: 12px; color: #7f8a9e; }
        QLabel#hint  { font-size: 12px; color: #8a93a6; }
        QTableView {
            background: #151a23;
            border: 1px solid #262d3a;
            border-radius: 10px;
            gridline-color: transparent;
            selection-background-color: #22304a;
            selection-color: #ffffff;
            outline: 0;
        }
        QTableView::item { padding: 2px 8px; border-bottom: 1px solid #1d232e; }
        QHeaderView::section {
            background: #1e2531;
            color: #98a3b7;
            border: none;
            border-bottom: 1px solid #262d3a;
            padding: 9px 8px;
            font-weight: 600;
        }
        QPushButton {
            background: #222a37;
            color: #dfe6f2;
            border: 1px solid #303a4b;
            border-radius: 8px;
            padding: 8px 16px;
        }
        QPushButton:hover  { background: #2b3546; }
        QPushButton:pressed{ background: #1c2330; }
        QPushButton#primary {
            background: #3f7ff5; border: 1px solid #5a92ff;
            color: #ffffff; font-weight: 600;
        }
        QPushButton#primary:hover { background: #4d8afa; }
        QSlider::groove:horizontal {
            height: 4px; background: #2a3242; border-radius: 2px;
        }
        QSlider::sub-page:horizontal { background: #4f9dff; border-radius: 2px; }
        QSlider::handle:horizontal {
            width: 14px; height: 14px; margin: -6px 0;
            background: #e6ecf6; border-radius: 7px;
        }
        QStatusBar { color: #8a93a6; font-size: 12px; }
        QScrollBar:vertical { background: transparent; width: 10px; }
        QScrollBar::handle:vertical {
            background: #333d4e; border-radius: 5px; min-height: 26px;
        }
        QScrollBar::add-line, QScrollBar::sub-line { height: 0; }
    )"));

    statusBar()->showMessage(QStringLiteral("ready"));
}

QWidget *MainWindow::buildSidePanel()
{
    auto *panel = new QFrame(this);
    panel->setObjectName(QStringLiteral("panel"));

    auto *v = new QVBoxLayout(panel);
    v->setContentsMargins(18, 16, 18, 16);
    v->setSpacing(12);

    auto *title = new QLabel(QStringLiteral("任务队列"), panel);
    title->setObjectName(QStringLiteral("title"));
    auto *sub = new QLabel(QStringLiteral("QAbstractTableModel + QTimer 增量刷新，QTableView 只重绘变化的格子"),
                           panel);
    sub->setObjectName(QStringLiteral("sub"));
    sub->setWordWrap(true);
    v->addWidget(title);
    v->addWidget(sub);

    m_view = new QTableView(panel);
    m_view->setModel(m_model);
    m_view->setItemDelegate(new ProgressDelegate(m_view));
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setEditTriggers(QAbstractItemView::DoubleClicked
                            | QAbstractItemView::SelectedClicked);
    m_view->setShowGrid(false);
    m_view->setWordWrap(false);
    m_view->verticalHeader()->setVisible(false);
    m_view->verticalHeader()->setDefaultSectionSize(40);
    m_view->horizontalHeader()->setHighlightSections(false);
    m_view->horizontalHeader()->setSectionResizeMode(TaskModel::Name, QHeaderView::Stretch);
    m_view->horizontalHeader()->setSectionResizeMode(TaskModel::Progress, QHeaderView::Fixed);
    m_view->horizontalHeader()->setSectionResizeMode(TaskModel::State, QHeaderView::Fixed);
    m_view->setColumnWidth(TaskModel::Progress, 190);
    m_view->setColumnWidth(TaskModel::State, 96);
    v->addWidget(m_view, 1);

    auto *btns = new QHBoxLayout;
    btns->setSpacing(10);
    auto *addBtn    = new QPushButton(QStringLiteral("＋ 新增任务"), panel);
    addBtn->setObjectName(QStringLiteral("primary"));
    auto *delBtn    = new QPushButton(QStringLiteral("删除选中"), panel);
    auto *toggleBtn = new QPushButton(QStringLiteral("开始 / 暂停"), panel);
    btns->addWidget(addBtn);
    btns->addWidget(delBtn);
    btns->addWidget(toggleBtn);
    btns->addStretch(1);
    v->addLayout(btns);

    auto *speedRow = new QHBoxLayout;
    speedRow->setSpacing(12);
    auto *sl = new QLabel(QStringLiteral("推进速度"), panel);
    m_speed = new QSlider(Qt::Horizontal, panel);
    m_speed->setRange(1, 12);
    m_speed->setValue(2);
    m_hint = new QLabel(QStringLiteral("每 120ms +2%"), panel);
    m_hint->setObjectName(QStringLiteral("hint"));
    m_hint->setMinimumWidth(112);
    speedRow->addWidget(sl);
    speedRow->addWidget(m_speed, 1);
    speedRow->addWidget(m_hint);
    v->addLayout(speedRow);

    // 主题色切换：点一下直接改自绘时钟的配色（自定义控件的属性接口）
    auto *colorRow = new QHBoxLayout;
    colorRow->setSpacing(10);
    auto *cl = new QLabel(QStringLiteral("时钟主题"), panel);
    colorRow->addWidget(cl);
    const QList<QPair<QString, QColor>> accents = {
        { QStringLiteral("·"), QColor(0x4f, 0x9d, 0xff) },
        { QStringLiteral("·"), QColor(0x62, 0xd4, 0x9a) },
        { QStringLiteral("·"), QColor(0xb0, 0x8b, 0xff) },
        { QStringLiteral("·"), QColor(0xff, 0x8a, 0x5c) }
    };
    for (const auto &a : accents) {
        auto *b = new QPushButton(a.first, panel);
        b->setCursor(Qt::PointingHandCursor);
        b->setFixedSize(22, 22);
        b->setFlat(true);
        b->setStyleSheet(QStringLiteral(
            "QPushButton { background: %1; border: 2px solid rgba(255,255,255,0.16); border-radius: 11px; }"
            "QPushButton:hover { border-color: rgba(255,255,255,0.78); }")
            .arg(a.second.name()));
        const QColor c = a.second;
        connect(b, &QPushButton::clicked, this, [this, c]() { m_clock->setAccent(c); });
        colorRow->addWidget(b);
    }
    colorRow->addStretch(1);
    v->addLayout(colorRow);

    connect(addBtn, &QPushButton::clicked, this, &MainWindow::addTask);
    connect(delBtn, &QPushButton::clicked, this, &MainWindow::removeCurrent);
    connect(toggleBtn, &QPushButton::clicked, this, &MainWindow::toggleCurrent);
    connect(m_speed, &QSlider::valueChanged, this, [this](int v) {
        m_hint->setText(QStringLiteral("每 120ms +%1%").arg(v));
    });

    // 初始示例数据，其中一条先跑一半再暂停，方便看状态色
    const QStringList seeds = {
        QStringLiteral("解析日志文件"),
        QStringLiteral("生成报表"),
        QStringLiteral("同步远端数据"),
        QStringLiteral("导出 CSV")
    };
    for (const QString &s : seeds) {
        m_model->addTask(s);
        ++m_seq;
    }
    for (int i = 0; i < 6; ++i)
        m_model->tick(3);          // 先把四条都推到 ~18%
    m_model->toggleRow(2);         // 两条暂停，看状态色
    m_model->toggleRow(3);
    m_view->selectRow(0);

    return panel;
}

void MainWindow::addTask()
{
    ++m_seq;
    m_model->addTask(QStringLiteral("新任务 %1").arg(m_seq));
    const int row = m_model->rowCount() - 1;
    m_view->selectRow(row);
    m_view->scrollToBottom();
}

void MainWindow::removeCurrent()
{
    QModelIndex idx = m_view->currentIndex();
    if (!idx.isValid())
        idx = m_model->index(0, 0);
    if (idx.isValid())
        m_model->removeTask(idx.row());
}

void MainWindow::toggleCurrent()
{
    QModelIndex idx = m_view->currentIndex();
    if (!idx.isValid() && m_model->rowCount() > 0)
        idx = m_model->index(0, 0);
    if (idx.isValid())
        m_model->toggleRow(idx.row());
}

void MainWindow::onTick()
{
    m_model->tick(m_speed ? m_speed->value() : 1);
    statusBar()->showMessage(QStringLiteral("Qt %1   |   运行中 %2 个任务   |   系统时间 %3")
                                 .arg(QStringLiteral(QT_VERSION_STR))
                                 .arg(m_model->runningCount())
                                 .arg(QTime::currentTime().toString("HH:mm:ss")));
}
