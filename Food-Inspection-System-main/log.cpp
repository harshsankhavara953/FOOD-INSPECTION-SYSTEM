#include "log.h"
#include "ui_log.h"
#include "applicationmanager.h"
#include "languagemanager.h"
#include <QHeaderView>
#include <QDate>
#include <QScrollBar>

Log::Log(ApplicationManager *appManager, QWidget *parent)
    : QWidget(parent), ui(new Ui::Log), app(appManager)
{
    ui->setupUi(this);

    // Set date defaults
    ui->dateFrom->setDate(QDate::currentDate().addMonths(-1));
    ui->dateTo->setDate(QDate::currentDate());

    // Table setup
    ui->logTable->horizontalHeader()->setStretchLastSection(true);
    ui->logTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    ui->logTable->verticalHeader()->setVisible(false);

    // Connections
    connect(ui->btnFilter, &QPushButton::clicked, this, &Log::onFilterClicked);
    connect(ui->btnReset, &QPushButton::clicked, this, &Log::onResetClicked);

    // Auto refresh every 10s for inspection logs + 5s for live logs
    refreshTimer = new QTimer(this);
    connect(refreshTimer, &QTimer::timeout, this, [this]() {
        loadLogs();
        loadLiveLogs();
    });
    refreshTimer->start(5000);

    // Language change
    auto *lm = LanguageManager::instance();
    connect(lm, &LanguageManager::languageChanged, this, [this, lm](const QString &) {
        ui->lblTitle->setText(lm->tr("logs"));
        ui->btnFilter->setText(" " + lm->tr("filter"));
        ui->btnReset->setText(" " + lm->tr("reset"));
        ui->lblLiveLogTitle->setText(lm->tr("live_logs"));
        ui->logTable->setHorizontalHeaderLabels({
            lm->tr("timestamp"), lm->tr("session_id"), lm->tr("food_name"),
            lm->tr("category"), lm->tr("result"), lm->tr("confidence"), lm->tr("total")
        });
    });
}

Log::~Log()
{
    if (refreshTimer->isActive()) refreshTimer->stop();
    delete ui;
}

void Log::loadLogs()
{
    if (!app || app->currentUserId <= 0) return;

    auto results = app->m_db.getAllAIResults(app->currentUserId);
    ui->logTable->setRowCount(0);

    for (const auto &row : results) {
        int r = ui->logTable->rowCount();
        ui->logTable->insertRow(r);
        ui->logTable->setItem(r, 0, new QTableWidgetItem(row["timestamp"]));
        ui->logTable->setItem(r, 1, new QTableWidgetItem(row["session_id"]));
        ui->logTable->setItem(r, 2, new QTableWidgetItem(row["food_name"]));
        ui->logTable->setItem(r, 3, new QTableWidgetItem(row["category"]));

        int good = row["good"].toInt();
        int bad = row["bad"].toInt();
        QString result = (good >= bad) ? "Good" : "Bad";
        auto *resultItem = new QTableWidgetItem(result);
        resultItem->setForeground(good >= bad ? QColor("#16a34a") : QColor("#dc2626"));
        ui->logTable->setItem(r, 4, resultItem);
        ui->logTable->setItem(r, 5, new QTableWidgetItem(row["conf_good"]));
        ui->logTable->setItem(r, 6, new QTableWidgetItem(row["total"]));
    }
}

void Log::loadLiveLogs()
{
    if (!app || app->currentUserId <= 0) return;

    auto logs = app->m_db.getLogs(app->currentUserId);
    ui->liveLogText->clear();

    for (const auto &logEntry : logs) {
        QString timestamp = logEntry.value("timestamp", "--");
        QString action    = logEntry.value("action", "--");
        QString status    = logEntry.value("status", "--");
        QString message   = logEntry.value("message", "--");

        QString color = (status == "SUCCESS") ? "#22d3ee" : "#f87171";
        QString line = QString("<span style='color:#94a3b8;'>[%1]</span> "
                               "<span style='color:%2;font-weight:bold;'>%3</span> "
                               "<span style='color:#e2e8f0;'>%4</span> — "
                               "<span style='color:#a5b4fc;'>%5</span>")
                           .arg(timestamp, color, action, status, message);
        ui->liveLogText->append(line);
    }

    // Auto-scroll to bottom
    QScrollBar *sb = ui->liveLogText->verticalScrollBar();
    sb->setValue(sb->maximum());
}

void Log::onFilterClicked()
{
    if (!app || app->currentUserId <= 0) return;

    QString startDate = ui->dateFrom->date().toString("yyyy-MM-dd");
    QString endDate = ui->dateTo->date().toString("yyyy-MM-dd");
    auto sessions = app->m_db.getSessionsByDateRange(app->currentUserId, startDate, endDate);

    ui->logTable->setRowCount(0);

    for (const auto &session : sessions) {
        int sessionId = session["id"].toInt();
        auto results = app->m_db.getAIResultsForSession(sessionId);

        for (const auto &row : results) {
            QString filterType = ui->filterCombo->currentText();
            int good = row["good"].toInt();
            int bad = row["bad"].toInt();
            QString result = (good >= bad) ? "Good" : "Bad";

            if (filterType == "Good" && result != "Good") continue;
            if (filterType == "Bad" && result != "Bad") continue;

            int r = ui->logTable->rowCount();
            ui->logTable->insertRow(r);
            ui->logTable->setItem(r, 0, new QTableWidgetItem(row["timestamp"]));
            ui->logTable->setItem(r, 1, new QTableWidgetItem(QString::number(sessionId)));
            ui->logTable->setItem(r, 2, new QTableWidgetItem(row["food_name"]));
            ui->logTable->setItem(r, 3, new QTableWidgetItem(row["category"]));

            auto *resultItem = new QTableWidgetItem(result == "Good" ? "Good" : "Bad");
            resultItem->setForeground(result == "Good" ? QColor("#16a34a") : QColor("#dc2626"));
            ui->logTable->setItem(r, 4, resultItem);
            ui->logTable->setItem(r, 5, new QTableWidgetItem(row["conf_good"]));
            ui->logTable->setItem(r, 6, new QTableWidgetItem(row["total"]));
        }
    }
}

void Log::onResetClicked()
{
    ui->dateFrom->setDate(QDate::currentDate().addMonths(-1));
    ui->dateTo->setDate(QDate::currentDate());
    ui->filterCombo->setCurrentIndex(0);
    loadLogs();
}
