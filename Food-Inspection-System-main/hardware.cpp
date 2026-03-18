#include "hardware.h"
#include "ui_hardware.h"
#include "applicationmanager.h"
#include "languagemanager.h"
#include <QRandomGenerator>
#include <QThread>

Hardware::Hardware(ApplicationManager *appManager, QWidget *parent)
    : QWidget(parent), ui(new Ui::Hardware), app(appManager)
{
    ui->setupUi(this);

    // Start software uptime timer
    uptimeTimer.start();

    // Show number of cores immediately (static value)
    int cores = QThread::idealThreadCount();
    ui->lblCoresValue->setText(QString::number(cores));
    ui->lblCoresDetail->setText(QString("%1 Logical Processors").arg(cores));

    // Refresh mock stats every 2 seconds
    statsTimer = new QTimer(this);
    connect(statsTimer, &QTimer::timeout, this, &Hardware::refreshStats);
    statsTimer->start(2000);

    // Initial fetch after 100ms
    QTimer::singleShot(100, this, &Hardware::refreshStats);

    // Language change
    auto *lm = LanguageManager::instance();
    connect(lm, &LanguageManager::languageChanged, this, [this, lm](const QString &) {
        ui->lblTitle->setText(lm->tr("hardware"));
        ui->lblCpuTitle->setText(lm->tr("cpu_usage"));
        ui->lblGpuTitle->setText(lm->tr("gpu_temp"));
        ui->lblRamTitle->setText(lm->tr("ram_usage"));
        ui->lblUptimeTitle->setText(lm->tr("software_uptime"));
        ui->lblCoresTitle->setText(lm->tr("number_of_cores"));
    });
}

Hardware::~Hardware()
{
    if (statsTimer->isActive()) statsTimer->stop();
    delete ui;
}

void Hardware::refreshStats()
{
    // ── CPU Usage (simulated) ──
    double cpu = 15.0 + QRandomGenerator::global()->bounded(60);
    ui->cpuBar->setValue(static_cast<int>(cpu));
    ui->lblCpuValue->setText(QString::number(cpu, 'f', 1) + "%");
    if (cpu > 80) ui->lblCpuValue->setStyleSheet("font-size:32px;font-weight:800;color:#dc2626;");
    else if (cpu > 60) ui->lblCpuValue->setStyleSheet("font-size:32px;font-weight:800;color:#f59e0b;");
    else ui->lblCpuValue->setStyleSheet("font-size:32px;font-weight:800;color:#16a34a;");

    // ── GPU Temperature (simulated °C) ──
    double gpuTemp = 35.0 + QRandomGenerator::global()->bounded(50);
    ui->gpuBar->setValue(static_cast<int>(gpuTemp));
    ui->lblGpuValue->setText(QString::number(gpuTemp, 'f', 0) + "°C");
    if (gpuTemp > 80) ui->lblGpuValue->setStyleSheet("font-size:32px;font-weight:800;color:#dc2626;");
    else if (gpuTemp > 65) ui->lblGpuValue->setStyleSheet("font-size:32px;font-weight:800;color:#f59e0b;");
    else ui->lblGpuValue->setStyleSheet("font-size:32px;font-weight:800;color:#16a34a;");

    // ── RAM Usage (simulated) ──
    double ram = 40.0 + QRandomGenerator::global()->bounded(40);
    ui->ramBar->setValue(static_cast<int>(ram));
    ui->lblRamValue->setText(QString::number(ram, 'f', 1) + "%");
    if (ram > 85) ui->lblRamValue->setStyleSheet("font-size:32px;font-weight:800;color:#dc2626;");
    else if (ram > 70) ui->lblRamValue->setStyleSheet("font-size:32px;font-weight:800;color:#f59e0b;");
    else ui->lblRamValue->setStyleSheet("font-size:32px;font-weight:800;color:#2563eb;");

    // ── Software Uptime (real timer) ──
    qint64 totalSecs = uptimeTimer.elapsed() / 1000;
    int h = static_cast<int>(totalSecs / 3600);
    int m = static_cast<int>((totalSecs % 3600) / 60);
    int s = static_cast<int>(totalSecs % 60);
    ui->lblUptimeValue->setText(QString("%1h %2m %3s").arg(h).arg(m).arg(s));
}
