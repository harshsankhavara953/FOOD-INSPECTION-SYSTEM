#include "home.h"
#include "ui_home.h"
#include "applicationmanager.h"
#include "databaseworker.h"
#include "languagemanager.h"
#include <QRandomGenerator>
#include <QDebug>

Home::Home(ApplicationManager *appManager, QWidget *parent)
    : QWidget(parent), ui(new Ui::Home), app(appManager)
{
    ui->setupUi(this);

    // Connect buttons
    connect(ui->btnStart, &QPushButton::clicked, this, &Home::onStartClicked);
    connect(ui->btnStop, &QPushButton::clicked, this, &Home::onStopClicked);

    // Navigation buttons — Camera can access Logs and Hardware
    connect(ui->btnViewLogs, &QPushButton::clicked, this, [this]() {
        emit navigateToLogs();
    });
    connect(ui->btnViewHardware, &QPushButton::clicked, this, [this]() {
        emit navigateToHardware();
    });

    // Simulation timer (generates dummy detections every 3s)
    simulationTimer = new QTimer(this);
    connect(simulationTimer, &QTimer::timeout, this, &Home::simulateDetection);

    // Session timer (updates time display every 1s)
    sessionTimer = new QTimer(this);
    connect(sessionTimer, &QTimer::timeout, this, &Home::updateSessionTimeDisplay);

    // Language change
    auto *lm = LanguageManager::instance();
    connect(lm, &LanguageManager::languageChanged, this, [this, lm](const QString &) {
        ui->lblCameraTitle->setText(lm->tr("camera_preview"));
        ui->cameraPreview->setText(lm->tr("camera_preview"));
        ui->btnStart->setText("  " + lm->tr("start"));
        ui->btnStop->setText("  " + lm->tr("stop"));
        ui->lblStatus->setText(sessionRunning ? lm->tr("session_running") : lm->tr("session_stopped"));
        ui->lblTimerTitle->setText(lm->tr("session_timing"));
        ui->lblDetTitle->setText(lm->tr("inspection_results"));
        ui->lblCountersTitle->setText(lm->tr("summary"));
        ui->btnViewLogs->setText(lm->tr("logs"));
        ui->btnViewHardware->setText(lm->tr("hardware"));
    });
}

Home::~Home()
{
    if (simulationTimer->isActive()) simulationTimer->stop();
    if (sessionTimer->isActive()) sessionTimer->stop();
    delete ui;
}

void Home::onStartClicked()
{
    if (sessionRunning) return;
    QDateTime now = QDateTime::currentDateTime();
    emit createSessionRequested(app->currentUserId, now.toString("yyyy-MM-dd"), now.toString("HH:mm:ss"));
}

void Home::handleSessionCreated(int sessionId)
{
    m_currentSessionId = sessionId;
    if (sessionId <= 0) { qDebug() << "Failed to create session"; return; }

    sessionRunning = true;
    resetCounters();

    ui->btnStart->setEnabled(false);
    ui->btnStop->setEnabled(true);
    ui->lblStatus->setText(LanguageManager::instance()->tr("session_running"));
    ui->lblStatus->setStyleSheet("font-size:14px;font-weight:600;padding:6px 12px;color:#16a34a;");

    elapsedTimer.start();
    sessionTimer->start(1000);
    simulationTimer->start(3000);
    qDebug() << "Session started:" << sessionId;
}

void Home::onStopClicked()
{
    if (!sessionRunning) return;
    sessionRunning = false;
    simulationTimer->stop();
    sessionTimer->stop();

    ui->btnStart->setEnabled(true);
    ui->btnStop->setEnabled(false);
    ui->lblStatus->setText(LanguageManager::instance()->tr("session_stopped"));
    ui->lblStatus->setStyleSheet("font-size:14px;font-weight:600;padding:6px 12px;color:#dc2626;");

    int totalSeconds = static_cast<int>(elapsedTimer.elapsed() / 1000);

    if (m_currentSessionId > 0 && totalDetected > 0) {
        emit insertAIResultRequested(m_currentSessionId, lastCategory, lastFoodName,
            totalDetected, goodCount, badCount, getAvgConfGood(), getAvgConfBad());
    }
    if (m_currentSessionId > 0) {
        emit endSessionRequested(m_currentSessionId,
            QDateTime::currentDateTime().toString("HH:mm:ss"), totalSeconds);
    }
    qDebug() << "Session stopped. Total:" << totalDetected << "Good:" << goodCount << "Bad:" << badCount;
}

void Home::handleSessionEnded(bool success) { if (success) qDebug() << "Session ended OK"; m_currentSessionId = -1; }
void Home::handleAIResultInserted(bool success) { qDebug() << "AI result saved:" << success; }

void Home::handleLogout()
{
    if (sessionRunning) onStopClicked();
    resetCounters();
    m_currentSessionId = -1;
}

void Home::simulateDetection()
{
    QStringList foods = {"Apple", "Banana", "Tomato", "Potato", "Carrot", "Orange", "Bread", "Rice"};
    QStringList categories = {"Fruit", "Fruit", "Vegetable", "Vegetable", "Vegetable", "Fruit", "Bakery", "Grain"};

    int idx = QRandomGenerator::global()->bounded(foods.size());
    bool isGood = QRandomGenerator::global()->bounded(100) < 70;
    float confidence = 0.65f + QRandomGenerator::global()->bounded(35) / 100.0f;

    lastFoodName = foods[idx];
    lastCategory = categories[idx];
    totalDetected++;

    if (isGood) { goodCount++; sumConfGood += confidence; }
    else { badCount++; sumConfBad += confidence; }

    ui->lblFoodName->setText(lastFoodName);
    ui->lblCategory->setText(lastCategory);
    ui->lblResult->setText(isGood ? "Good" : "Bad");
    ui->lblResult->setStyleSheet(isGood
        ? "font-size:14px;color:#16a34a;font-weight:700;"
        : "font-size:14px;color:#dc2626;font-weight:700;");
    ui->lblConfidence->setText(QString::number(confidence * 100, 'f', 1) + "%");
    ui->lblTotal->setText(QString::number(totalDetected));
    ui->lblGood->setText(QString::number(goodCount));
    ui->lblBad->setText(QString::number(badCount));
}

void Home::updateSessionTimeDisplay()
{
    qint64 secs = elapsedTimer.elapsed() / 1000;
    ui->lblSessionTime->setText(QString("%1:%2:%3")
        .arg(secs/3600, 2, 10, QChar('0'))
        .arg((secs%3600)/60, 2, 10, QChar('0'))
        .arg(secs%60, 2, 10, QChar('0')));
}

void Home::resetCounters()
{
    totalDetected = goodCount = badCount = 0;
    sumConfGood = sumConfBad = 0.0f;
    lastFoodName = lastCategory = "--";
    ui->lblFoodName->setText("--");
    ui->lblCategory->setText("--");
    ui->lblResult->setText("--");
    ui->lblConfidence->setText("--");
    ui->lblTotal->setText("0");
    ui->lblGood->setText("0");
    ui->lblBad->setText("0");
    ui->lblSessionTime->setText("00:00:00");
}
