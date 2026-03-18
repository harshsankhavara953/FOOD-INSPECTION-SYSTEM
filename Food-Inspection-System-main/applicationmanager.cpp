#include "applicationmanager.h"
#include "mainwindow.h"
#include "login.h"
#include "home.h"
#include "dashboard.h"
#include "report.h"
#include "log.h"
#include "setting.h"
#include "hardware.h"
#include <QDebug>
#include <QApplication>
#include <QSettings>

ApplicationManager::ApplicationManager(QObject *parent)
    : QObject(parent)
{
    if (!m_db.openDatabase("Food_Inspection_System.db"))
        qDebug() << "Database failed to open!";

    // Initialize worker thread
    initializeWorkerThread();

    // Load saved language
    QSettings settings("IRS", "FoodInspectionAI");
    QString savedLang = settings.value("Language", "en").toString();
    LanguageManager::instance()->setLanguage(savedLang);

    // Create main window (creates all page widgets)
    mainWindow = new MainWindow(this, &m_db);

    setupConnections();
}

ApplicationManager::~ApplicationManager()
{
    if (m_workerThread) {
        m_workerThread->quit();
        m_workerThread->wait();
        delete m_workerThread;
    }
}

void ApplicationManager::initializeWorkerThread()
{
    m_workerThread = new QThread(this);
    m_dbWorker = new DatabaseWorker(&m_db);
    m_dbWorker->moveToThread(m_workerThread);
    m_workerThread->start();
    qDebug() << "Worker thread initialized";
}

void ApplicationManager::start()
{
    mainWindow->showMaximized();
}

void ApplicationManager::setupConnections()
{
    auto *login     = mainWindow->login;
    auto *dashboard = mainWindow->dashboard;
    auto *home      = mainWindow->home;
    auto *report    = mainWindow->report;
    auto *log       = mainWindow->log;

    // ── Login ──
    connect(login, &Login::loginCheckRequested, m_dbWorker, &DatabaseWorker::checkLoginAsync);
    connect(m_dbWorker, &DatabaseWorker::loginCheckResult, login, &Login::handleLoginCheckResult);

    connect(login, &Login::loginSuccess, this, [this, dashboard](int userId) {
        qDebug() << "Login success. User ID:" << userId;
        currentUserId = userId;

        // Create a login session
        currentSessionId = m_db.createSession(userId,
            QDateTime::currentDateTime().toString("yyyy-MM-dd"),
            QDateTime::currentDateTime().toString("HH:mm:ss"));

        // Log the login
        m_db.insertLog(userId, "LOGIN", "SUCCESS", "User logged in");

        // Refresh dashboard stats
        dashboard->refreshStats();

        // Show main app
        mainWindow->showMainApp();
    });

    // ── Home (Vision) ──
    home->setDatabaseWorker(m_dbWorker);

    connect(home, &Home::createSessionRequested, m_dbWorker, &DatabaseWorker::createSessionAsync);
    connect(m_dbWorker, &DatabaseWorker::sessionCreated, home, &Home::handleSessionCreated);

    connect(home, &Home::endSessionRequested, m_dbWorker, &DatabaseWorker::endSessionAsync);
    connect(m_dbWorker, &DatabaseWorker::sessionEnded, home, &Home::handleSessionEnded);

    connect(home, &Home::insertAIResultRequested, m_dbWorker, &DatabaseWorker::insertAIResultAsync);
    connect(m_dbWorker, &DatabaseWorker::aiResultInserted, home, &Home::handleAIResultInserted);

    // When session ends, refresh dashboard and logs
    connect(m_dbWorker, &DatabaseWorker::sessionEnded, this, [dashboard, log](bool) {
        dashboard->refreshStats();
        log->loadLogs();
    });

    // ── Camera → Logs / Hardware navigation ──
    connect(home, &Home::navigateToLogs, this, [this]() {
        mainWindow->contentStack->setCurrentIndex(2);  // Logs index
        mainWindow->setActiveSidebarButton(2);
    });
    connect(home, &Home::navigateToHardware, this, [this]() {
        mainWindow->contentStack->setCurrentIndex(3);  // Hardware index
        mainWindow->setActiveSidebarButton(3);
    });

    // ── Sidebar navigation triggers data refresh ──
    // Dashboard refreshes its stats when shown
    connect(mainWindow->contentStack, &QStackedWidget::currentChanged, this, [this, dashboard, log](int index) {
        if (index == 0) dashboard->refreshStats();
        if (index == 2) log->loadLogs();
    });
}
