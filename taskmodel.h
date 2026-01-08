#pragma once

#include <QAbstractListModel>
#include "task.h"

class TaskModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Roles {
        TitleRole = Qt::UserRole + 1,
        DeadlineRole,
        DoneRole,
        RemainingRole
    };

    explicit TaskModel(QObject* parent = nullptr);

    // Required overrides
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    bool setData(const QModelIndex& index, const QVariant& value, int role) override;
    Qt::ItemFlags flags(const QModelIndex& index) const override;

    // API
    void addTask(const Task& task);
    void removeTask(int row);
    void setDone(int row, bool done);

    QVector<Task>& tasks();

private:
    QVector<Task> m_tasks;
};
