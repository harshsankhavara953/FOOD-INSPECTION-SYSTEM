#include "mainwindow.h"
#include "applicationmanager.h"
#include "languagemanager.h"
#include "login.h"
#include "dashboard.h"
#include "home.h"
#include "report.h"
#include "log.h"
#include "setting.h"
#include "hardware.h"
#include <QTimer>
#include <QDateTime>
#include <QIcon>

MainWindow::MainWindow(ApplicationManager *appManager, DatabaseManager *db, QWidget *parent)
    : QMainWindow(parent), m_appManager(appManager)
{
    // ── Create all page widgets ──
    login     = new Login(db, this);
    dashboard = new Dashboard(appManager, this);
    home      = new Home(appManager, this);
    report    = new Report(appManager, this);
    log       = new Log(appManager, this);
    setting   = new Setting(appManager, this);
    hardware  = new Hardware(appManager, this);

    // ── Main stacked widget: Login vs Main App ──
    stack = new QStackedWidget(this);

    // Page 0: Login (full page, no sidebar)
    stack->addWidget(login);

    // Page 1: Main app with sidebar
    mainContent = new QWidget(this);
    auto *mainHLayout = new QHBoxLayout(mainContent);
    mainHLayout->setContentsMargins(0, 0, 0, 0);
    mainHLayout->setSpacing(0);

    // Sidebar
    createSidebar();
    mainHLayout->addWidget(sidebarFrame);

    // Right side: header + content
    auto *rightWidget = new QWidget;
    auto *rightLayout = new QVBoxLayout(rightWidget);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(0);

    createHeader(rightLayout);

    // Content stack
    contentStack = new QStackedWidget;
    contentStack->addWidget(dashboard);  // 0
    contentStack->addWidget(home);       // 1
    contentStack->addWidget(log);        // 2
    contentStack->addWidget(hardware);   // 3
    contentStack->addWidget(report);     // 4
    contentStack->addWidget(setting);    // 5

    rightLayout->addWidget(contentStack, 1);
    mainHLayout->addWidget(rightWidget, 1);

    stack->addWidget(mainContent);

    setCentralWidget(stack);
    stack->setCurrentIndex(0);  // start on login

    setWindowTitle("Food Inspection System");
    setMinimumSize(1200, 700);
}

void MainWindow::createSidebar()
{
    sidebarFrame = new QFrame;
    sidebarFrame->setObjectName("sidebarFrame");
    sidebarFrame->setFixedWidth(220);

    auto *sidebarLayout = new QVBoxLayout(sidebarFrame);
    sidebarLayout->setContentsMargins(12, 20, 12, 20);
    sidebarLayout->setSpacing(6);

    // Logo / App name
    auto *logoLabel = new QLabel("FIS");
    logoLabel->setObjectName("titleLabel");
    logoLabel->setAlignment(Qt::AlignCenter);

    // Add app logo icon next to title
    auto *logoRow = new QHBoxLayout;
    logoRow->setSpacing(8);
    logoRow->setAlignment(Qt::AlignCenter);
    auto *logoIcon = new QLabel;
    // logoIcon->setPixmap(QPixmap(":/images/logo.png").scaled(36, 36, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    logoIcon->setFixedSize(36, 36);
    logoIcon->setAlignment(Qt::AlignCenter);
    logoRow->addWidget(logoIcon);
    logoLabel->setStyleSheet("font-size: 24px; font-weight: 800; padding: 0px;");
    logoRow->addWidget(logoLabel);
    sidebarLayout->addLayout(logoRow);

    sidebarLayout->addSpacing(20);

    // Navigation buttons with proper PNG icons
    struct NavItem {
        QString iconPath;
        QString textKey;
    };
    QList<NavItem> navItems = {
        {":/images/home.png",     "dashboard"},
        {":/images/camera.png",   "vision"},
        {":/images/log.png",      "logs"},
        {":/images/hardware.png", "hardware"},
        {":/images/report.png",   "reports"},
        {":/images/setting.png",  "settings"}
    };

    auto *langMgr = LanguageManager::instance();

    for (int i = 0; i < navItems.size(); ++i) {
        auto *btn = new QPushButton(langMgr->tr(navItems[i].textKey));
        btn->setIcon(QIcon(navItems[i].iconPath));
        btn->setIconSize(QSize(22, 22));
        btn->setCheckable(true);
        btn->setMinimumHeight(44);
        sidebarButtons.append(btn);
        sidebarLayout->addWidget(btn);

        connect(btn, &QPushButton::clicked, this, [this, i]() {
            contentStack->setCurrentIndex(i);
            setActiveSidebarButton(i);
        });
    }

    sidebarLayout->addStretch();

    // Logout button with icon
    auto *logoutBtn = new QPushButton(langMgr->tr("logout"));
    logoutBtn->setIcon(QIcon(":/images/logout.png"));
    logoutBtn->setIconSize(QSize(22, 22));
    logoutBtn->setObjectName("btnDanger");
    logoutBtn->setMinimumHeight(44);
    sidebarLayout->addWidget(logoutBtn);

    connect(logoutBtn, &QPushButton::clicked, this, [this]() {
        showLogin();
    });

    // Set first button active
    if (!sidebarButtons.isEmpty()) {
        sidebarButtons[0]->setChecked(true);
    }

    // Listen for language changes to update sidebar text
    connect(langMgr, &LanguageManager::languageChanged, this, [=](const QString &) {
        QList<NavItem> items = {
            {":/images/home.png",     "dashboard"},
            {":/images/camera.png",   "vision"},
            {":/images/log.png",      "logs"},
            {":/images/hardware.png", "hardware"},
            {":/images/report.png",   "reports"},
            {":/images/setting.png",  "settings"}
        };
        for (int i = 0; i < items.size() && i < sidebarButtons.size(); ++i) {
            sidebarButtons[i]->setText(langMgr->tr(items[i].textKey));
        }
        logoutBtn->setText(langMgr->tr("logout"));
        logoLabel->setText("FIS");
    });
}

void MainWindow::createHeader(QVBoxLayout *rightLayout)
{
    auto *headerFrame = new QFrame;
    headerFrame->setObjectName("headerFrame");
    headerFrame->setFixedHeight(60);

    auto *headerLayout = new QHBoxLayout(headerFrame);
    headerLayout->setContentsMargins(20, 0, 20, 0);

    auto *headerTitle = new QLabel("Food Inspection System");
    headerTitle->setStyleSheet("font-size: 18px; font-weight: 700;");
    headerLayout->addWidget(headerTitle);

    headerLayout->addStretch();

    // Hardware monitor button in header (accessible from all pages)
    auto *hwBtn = new QPushButton("Hardware");
    hwBtn->setIcon(QIcon(":/images/hardware.png"));
    hwBtn->setIconSize(QSize(20, 20));
    hwBtn->setFixedHeight(36);
    hwBtn->setStyleSheet("font-size: 13px; font-weight: 600; padding: 6px 14px; border-radius: 8px;");
    headerLayout->addWidget(hwBtn);

    connect(hwBtn, &QPushButton::clicked, this, [this]() {
        contentStack->setCurrentIndex(3); // hardware index
        setActiveSidebarButton(3);
    });

    headerLayout->addSpacing(12);

    headerDateTime = new QLabel;
    headerDateTime->setStyleSheet("font-size: 14px; font-weight: 600;");
    headerLayout->addWidget(headerDateTime);

    rightLayout->addWidget(headerFrame);

    // Update datetime every second
    headerTimer = new QTimer(this);
    connect(headerTimer, &QTimer::timeout, this, [this]() {
        headerDateTime->setText(QDateTime::currentDateTime().toString("ddd, MMM dd yyyy  hh:mm:ss AP"));
    });
    headerTimer->start(1000);
    headerDateTime->setText(QDateTime::currentDateTime().toString("ddd, MMM dd yyyy  hh:mm:ss AP"));

    // Update header title on language change
    connect(LanguageManager::instance(), &LanguageManager::languageChanged, this, [=](const QString &) {
        headerTitle->setText(LanguageManager::instance()->tr("app_title"));
    });
}

void MainWindow::showLogin()
{
    stack->setCurrentIndex(0);
}

void MainWindow::showMainApp()
{
    stack->setCurrentIndex(1);
    contentStack->setCurrentIndex(0);
    setActiveSidebarButton(0);
}

void MainWindow::setActiveSidebarButton(int index)
{
    for (int i = 0; i < sidebarButtons.size(); ++i) {
        sidebarButtons[i]->setChecked(i == index);
    }
}
