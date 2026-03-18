#ifndef APPLICATIONMANAGER_H
#define APPLICATIONMANAGER_H

#include <QObject>
#include <QThread>

#include "databasemanager.h"
#include "databaseworker.h"
#include "languagemanager.h"

class MainWindow;
class Login;
class Home;
class Report;
class Dashboard;
class Log;
class Setting;
class Hardware;

class ApplicationManager : public QObject
{
    Q_OBJECT

public:
    explicit ApplicationManager(QObject *parent = nullptr);
    ~ApplicationManager();
    void start();

    DatabaseManager m_db;
    DatabaseWorker *m_dbWorker = nullptr;
    QThread *m_workerThread = nullptr;

    int currentUserId = -1;
    int currentSessionId = -1;

    MainWindow *mainWindow = nullptr;

private:
    void setupConnections();
    void initializeWorkerThread();
};

#endif // APPLICATIONMANAGER_H
