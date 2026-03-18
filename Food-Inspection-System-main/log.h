#ifndef LOG_H
#define LOG_H

#include <QWidget>
#include <QTimer>
#include <QTextEdit>

namespace Ui { class Log; }
class ApplicationManager;

class Log : public QWidget
{
    Q_OBJECT

public:
    explicit Log(ApplicationManager *app, QWidget *parent = nullptr);
    ~Log();

public slots:
    void loadLogs();

signals:
    void goBackHome();

private slots:
    void onFilterClicked();
    void onResetClicked();
    void loadLiveLogs();

private:
    Ui::Log *ui;
    ApplicationManager *app;
    QTimer *refreshTimer;
};

#endif // LOG_H
