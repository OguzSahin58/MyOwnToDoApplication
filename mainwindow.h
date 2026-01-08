#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QCloseEvent>
#include <QTimer>

#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_addTask_clicked();

    void on_deleteTask_clicked();

    void on_doneTask_clicked();

    void clearCurrentItems();

    void updateProgress();

    QString dataFilePath() const;

    void updateTaskDisplay();  // New slot

private:
    Ui::MainWindow *ui;
    void saveTasks();
    void loadTasks();
    void closeEvent(QCloseEvent *event);
    QString formatRemaining(const QDateTime &deadline);
    void updateDeadlines();
    QTimer* displayTimer;  // New timer
    QString formatTimeRemaining(const QDateTime& deadline) const;  // New helper
};
#endif // MAINWINDOW_H
