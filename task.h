#pragma once

#include <QString>
#include <QDateTime>

struct Task
{
    QString title;
    QDateTime deadline;
    bool done = false;
};
