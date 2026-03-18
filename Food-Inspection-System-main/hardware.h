#ifndef HARDWARE_H
#define HARDWARE_H

#include <QWidget>
#include <QTimer>
#include <QElapsedTimer>

namespace Ui { class Hardware; }
class ApplicationManager;

class Hardware : public QWidget
{
    Q_OBJECT

public:
    explicit Hardware(ApplicationManager *appManager, QWidget *parent = nullptr);
    ~Hardware();

private slots:
    void refreshStats();

private:
    Ui::Hardware *ui;
    ApplicationManager *app;
    QTimer *statsTimer;
    QElapsedTimer uptimeTimer;  // tracks software uptime since construction
};

#endif // HARDWARE_H
