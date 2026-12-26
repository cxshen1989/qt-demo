#ifndef TASKMODEL_H
#define TASKMODEL_H

#include <QAbstractTableModel>
#include <QString>
#include <QVector>

struct TaskItem {
    QString name;
    int     progress = 0;      // 0 ~ 100
    bool    running  = false;
};

/**
 * 自定义表格模型：不用 QTableWidget，直接实现 QAbstractTableModel，
 * 配合 QTableView + 自定义 delegate 渲染进度条。
 */
class TaskModel : public QAbstractTableModel
{
    Q_OBJECT
public:
    enum Column { Name = 0, Progress, State, ColumnCount };
    enum Role  { ProgressRole = Qt::UserRole + 1 };

    explicit TaskModel(QObject *parent = nullptr);

    int      rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int      columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    bool     setData(const QModelIndex &index, const QVariant &value, int role = Qt::EditRole) override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;

    void addTask(const QString &name);
    void removeTask(int row);
    void toggleRow(int row);
    void tick(int step);

    int  runningCount() const;

private:
    QVector<TaskItem> m_items;
};

#endif // TASKMODEL_H
