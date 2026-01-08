#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    loadTasks();

    // Create timer that updates display every minute
    displayTimer = new QTimer(this);
    connect(displayTimer, &QTimer::timeout, this, &MainWindow::updateTaskDisplay);
    displayTimer->start(60000); // Update every 60 seconds

    // Initial update
    updateTaskDisplay();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    saveTasks();
    QMainWindow::closeEvent(event);
}

QString MainWindow::dataFilePath() const
{
    QString dir = QStandardPaths::writableLocation(
        QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir + "/tasks.json";
}

QString MainWindow::formatTimeRemaining(const QDateTime& deadline) const
{
    QDateTime now = QDateTime::currentDateTime();
    qint64 secsTo = now.secsTo(deadline);

    if (secsTo < 0) {
        // Overdue
        qint64 secsOverdue = -secsTo;
        int daysOverdue = secsOverdue / 86400;
        int hoursOverdue = (secsOverdue % 86400) / 3600;

        if (daysOverdue > 0)
            return QString("⚠️ %1d %2h overdue").arg(daysOverdue).arg(hoursOverdue);
        else if (hoursOverdue > 0)
            return QString("⚠️ %1h overdue").arg(hoursOverdue);
        else
            return QString("⚠️ Overdue");
    }

    int days = secsTo / 86400;
    int hours = (secsTo % 86400) / 3600;
    int minutes = (secsTo % 3600) / 60;

    if (days > 0)
        return QString("📅 %1d %2h left").arg(days).arg(hours);
    else if (hours > 0)
        return QString("⏰ %1h %2m left").arg(hours).arg(minutes);
    else
        return QString("⏰ %1m left").arg(minutes);
}

void MainWindow::updateTaskDisplay()
{
    // Update all undone tasks to show current time remaining
    for (int i = 0; i < ui->listUndone->count(); ++i) {
        QListWidgetItem* item = ui->listUndone->item(i);

        if (item->data(Qt::UserRole).isValid()) {
            QDateTime deadline = item->data(Qt::UserRole).toDateTime();
            QString taskText = item->data(Qt::UserRole + 1).toString(); // Store original text

            QString displayText = QString("%1 - %2")
                                      .arg(taskText)
                                      .arg(formatTimeRemaining(deadline));

            item->setText(displayText);

            // Color code overdue tasks
            QDateTime now = QDateTime::currentDateTime();
            if (now > deadline) {
                item->setForeground(Qt::red);
            } else if (now.secsTo(deadline) < 86400) { // Less than 1 day
                item->setForeground(QColor(255, 140, 0)); // Orange
            } else {
                item->setForeground(Qt::black);
            }
        }
    }
}

void MainWindow::saveTasks()
{
    QJsonObject root;
    QJsonArray undoneArray;
    QJsonArray doneArray;

    for (int i = 0; i < ui->listUndone->count(); ++i) {
        QJsonObject obj;
        QListWidgetItem* item = ui->listUndone->item(i);

        // Save original task text (without time display)
        obj["text"] = item->data(Qt::UserRole + 1).toString();

        // Save deadline
        if (item->data(Qt::UserRole).isValid()) {
            obj["deadline"] = item->data(Qt::UserRole).toDateTime()
            .toString(Qt::ISODate);
        }
        undoneArray.append(obj);
    }

    for (int i = 0; i < ui->listDone->count(); ++i) {
        QJsonObject obj;
        QListWidgetItem* item = ui->listDone->item(i);
        obj["text"] = item->data(Qt::UserRole + 1).toString();

        if (item->data(Qt::UserRole).isValid()) {
            obj["deadline"] = item->data(Qt::UserRole).toDateTime()
            .toString(Qt::ISODate);
        }
        doneArray.append(obj);
    }

    root["undone"] = undoneArray;
    root["done"] = doneArray;

    QFile file(dataFilePath());
    if (!file.open(QIODevice::WriteOnly))
        return;

    file.write(QJsonDocument(root).toJson());
    file.close();
}

void MainWindow::loadTasks()
{
    QFile file(dataFilePath());
    if (!file.open(QIODevice::ReadOnly))
        return;

    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();

    if (!doc.isObject())
        return;

    QJsonObject root = doc.object();

    ui->listUndone->clear();
    ui->listDone->clear();

    for (const QJsonValue& val : root["undone"].toArray()) {
        QJsonObject taskObj = val.toObject();
        QString text = taskObj["text"].toString();

        QListWidgetItem* item = new QListWidgetItem();
        item->setFlags(item->flags() | Qt::ItemIsEditable);

        // Store original text
        item->setData(Qt::UserRole + 1, text);

        // Load and store deadline
        if (taskObj.contains("deadline")) {
            QDateTime deadline = QDateTime::fromString(
                taskObj["deadline"].toString(), Qt::ISODate);
            item->setData(Qt::UserRole, deadline);
        }

        ui->listUndone->addItem(item);
    }

    for (const QJsonValue& val : root["done"].toArray()) {
        QJsonObject taskObj = val.toObject();
        QString text = taskObj["text"].toString();

        QListWidgetItem* item = new QListWidgetItem(text);
        item->setFlags(item->flags() | Qt::ItemIsEditable);

        item->setData(Qt::UserRole + 1, text);

        if (taskObj.contains("deadline")) {
            QDateTime deadline = QDateTime::fromString(
                taskObj["deadline"].toString(), Qt::ISODate);
            item->setData(Qt::UserRole, deadline);
        }

        ui->listDone->addItem(item);
    }

    updateProgress();
}

void MainWindow::on_addTask_clicked()
{
    if (ui->inputTask->text().isEmpty())
        return;

    int days = ui->spinDays->value();
    QDateTime deadline = QDateTime::currentDateTime().addDays(days);

    QListWidgetItem* item = new QListWidgetItem();
    item->setFlags(item->flags() | Qt::ItemIsEditable);

    // Store original task text and deadline
    item->setData(Qt::UserRole, deadline);
    item->setData(Qt::UserRole + 1, ui->inputTask->text());

    ui->listUndone->insertItem(0, item);
    ui->inputTask->clear();
    ui->inputTask->setFocus();

    clearCurrentItems();
    updateProgress();
    updateTaskDisplay(); // Update display immediately
    saveTasks();
}

void MainWindow::on_deleteTask_clicked()
{
    QListWidgetItem* item = nullptr;

    if (!ui->listUndone->selectedItems().isEmpty())
        item = ui->listUndone->takeItem(ui->listUndone->currentRow());
    else if (!ui->listDone->selectedItems().isEmpty())
        item = ui->listDone->takeItem(ui->listDone->currentRow());

    delete item;
    clearCurrentItems();
    updateProgress();
    saveTasks();
}

void MainWindow::on_doneTask_clicked()
{
    if (ui->listUndone->selectedItems().isEmpty())
        return;

    QListWidgetItem* item =
        ui->listUndone->takeItem(ui->listUndone->currentRow());

    // When moved to done, show completion with original text
    QString originalText = item->data(Qt::UserRole + 1).toString();
    item->setText(originalText + " ✓");
    item->setForeground(Qt::darkGreen);

    ui->listDone->insertItem(0, item);
    clearCurrentItems();
    updateProgress();
    saveTasks();
}

void MainWindow::clearCurrentItems()
{
    ui->listUndone->setCurrentItem(nullptr);
    ui->listDone->setCurrentItem(nullptr);
}

void MainWindow::updateProgress()
{
    int doneCount   = ui->listDone->count();
    int undoneCount = ui->listUndone->count();
    int total       = doneCount + undoneCount;

    if (total == 0) {
        ui->progressBar->setValue(0);
        return;
    }

    int progress = static_cast<int>(
        (static_cast<double>(doneCount) / total) * 100
        );

    ui->progressBar->setValue(progress);
}
