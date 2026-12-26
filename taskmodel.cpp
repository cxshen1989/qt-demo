#include "taskmodel.h"

#include <QColor>

TaskModel::TaskModel(QObject *parent)
    : QAbstractTableModel(parent)
{
}

int TaskModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_items.size();
}

int TaskModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant TaskModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.size())
        return QVariant();

    const TaskItem &it = m_items.at(index.row());

    switch (role) {
    case Qt::DisplayRole:
        switch (index.column()) {
        case Name:     return it.name;
        case Progress: return it.progress;
        case State:
            if (it.running)          return QStringLiteral("运行中");
            if (it.progress >= 100)  return QStringLiteral("已完成");
            return QStringLiteral("已暂停");
        default: break;
        }
        break;

    case Qt::TextAlignmentRole:
        if (index.column() == Progress || index.column() == State)
            return int(Qt::AlignCenter);
        return int(Qt::AlignVCenter | Qt::AlignLeft);

    case Qt::ForegroundRole:
        if (index.column() == State) {
            if (it.running)         return QColor(0x62, 0xd4, 0x9a);
            if (it.progress >= 100) return QColor(0x8a, 0x93, 0xa6);
            return QColor(0xf0, 0xb3, 0x5e);
        }
        break;

    case Qt::ToolTipRole:
        return QStringLiteral("%1  ·  %2%").arg(it.name).arg(it.progress);

    case ProgressRole:
        return it.progress;

    default:
        break;
    }
    return QVariant();
}

bool TaskModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (!index.isValid() || index.row() >= m_items.size())
        return false;

    if (role == Qt::EditRole && index.column() == Name) {
        const QString text = value.toString().trimmed();
        if (text.isEmpty())
            return false;
        m_items[index.row()].name = text;
        emit dataChanged(index, index, { Qt::DisplayRole, Qt::EditRole });
        return true;
    }
    return false;
}

Qt::ItemFlags TaskModel::flags(const QModelIndex &index) const
{
    Qt::ItemFlags f = QAbstractTableModel::flags(index);
    if (index.isValid() && index.column() == Name)
        f |= Qt::ItemIsEditable;
    return f;
}

QVariant TaskModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (role != Qt::DisplayRole)
        return QVariant();

    if (orientation == Qt::Horizontal) {
        switch (section) {
        case Name:     return QStringLiteral("任务名称（双击可改）");
        case Progress: return QStringLiteral("进度");
        case State:    return QStringLiteral("状态");
        default: break;
        }
    } else {
        return section + 1;
    }
    return QVariant();
}

void TaskModel::addTask(const QString &name)
{
    beginInsertRows(QModelIndex(), m_items.size(), m_items.size());
    TaskItem t;
    t.name = name;
    t.progress = 0;
    t.running = true;
    m_items.append(t);
    endInsertRows();
}

void TaskModel::removeTask(int row)
{
    if (row < 0 || row >= m_items.size())
        return;
    beginRemoveRows(QModelIndex(), row, row);
    m_items.removeAt(row);
    endRemoveRows();
}

void TaskModel::toggleRow(int row)
{
    if (row < 0 || row >= m_items.size())
        return;

    TaskItem &t = m_items[row];
    if (t.progress >= 100) {          // 已完成的再点一次 = 重跑
        t.progress = 0;
        t.running = true;
    } else {
        t.running = !t.running;
    }
    emit dataChanged(index(row, Progress), index(row, State),
                     { Qt::DisplayRole, Qt::ForegroundRole, ProgressRole });
}

void TaskModel::tick(int step)
{
    if (m_items.isEmpty() || step <= 0)
        return;

    for (int i = 0; i < m_items.size(); ++i) {
        TaskItem &t = m_items[i];
        if (!t.running)
            continue;

        const int next = qMin(100, t.progress + step);
        if (next == t.progress)
            continue;

        t.progress = next;
        if (t.progress >= 100)
            t.running = false;

        emit dataChanged(index(i, Progress), index(i, State),
                         { Qt::DisplayRole, Qt::ForegroundRole, ProgressRole });
    }
}

int TaskModel::runningCount() const
{
    int n = 0;
    for (const TaskItem &t : m_items) {
        if (t.running)
            ++n;
    }
    return n;
}
