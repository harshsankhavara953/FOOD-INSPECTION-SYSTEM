#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QFrame>

class ApplicationManager;
class DatabaseManager;
class Login;
class Dashboard;
class Home;
class Report;
class Log;
class Setting;
class Hardware;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(ApplicationManager *appManager, DatabaseManager *db, QWidget *parent = nullptr);

    QStackedWidget *stack;
    QWidget *mainContent;     // holds sidebar + content
    QFrame *sidebarFrame;

    Login *login;
    Dashboard *dashboard;
    Home *home;
    Report *report;
    Log *log;
    Setting *setting;
    Hardware *hardware;

    void showLogin();
    void showMainApp();
    void setActiveSidebarButton(int index);

public:
    QStackedWidget *contentStack;

private:
    ApplicationManager *m_appManager;
    QList<QPushButton*> sidebarButtons;

    void createSidebar();
    void createHeader(QVBoxLayout *rightLayout);
    QLabel *headerDateTime;
    QTimer *headerTimer;
};

#endif // MAINWINDOW_H
