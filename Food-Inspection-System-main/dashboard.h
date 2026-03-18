#ifndef DASHBOARD_H
#define DASHBOARD_H

#include <QWidget>

namespace Ui { class Dashboard; }
class ApplicationManager;

class Dashboard : public QWidget
{
    Q_OBJECT

public:
    explicit Dashboard(ApplicationManager *app, QWidget *parent = nullptr);
    ~Dashboard();
    void refreshStats();

signals:
    void logoutSuccess();

private:
    Ui::Dashboard *ui;
    ApplicationManager *app;
};

#endif // DASHBOARD_H
