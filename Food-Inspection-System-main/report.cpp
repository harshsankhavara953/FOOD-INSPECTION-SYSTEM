#include "report.h"
#include "ui_report.h"
#include "applicationmanager.h"
#include "languagemanager.h"
#include "setting.h"
#include <QHeaderView>
#include <QDate>
#include <QPrinter>
#include <QPainter>
#include <QFileDialog>
#include <QMessageBox>
#include <QPixmap>
#include<QtCharts>

Report::Report(ApplicationManager *appManager, QWidget *parent)
    : QWidget(parent), ui(new Ui::Report), app(appManager)
{
    ui->setupUi(this);

    // Set date defaults
    ui->dateFrom->setDate(QDate::currentDate().addMonths(-1));
    ui->dateTo->setDate(QDate::currentDate());

    // Table setup
    ui->sessionsTable->horizontalHeader()->setStretchLastSection(true);
    ui->sessionsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    ui->sessionsTable->verticalHeader()->setVisible(false);

    // Create chart views and add to layout frames
    pieChartView = new QChartView;
    pieChartView->setRenderHint(QPainter::Antialiasing);
    pieChartView->setMinimumHeight(240);
    ui->pieLayout->addWidget(pieChartView);

    barChartView = new QChartView;
    barChartView->setRenderHint(QPainter::Antialiasing);
    barChartView->setMinimumHeight(240);
    ui->barLayout->addWidget(barChartView);

    // Connections
    connect(ui->btnSearch, &QPushButton::clicked, this, &Report::onFilterClicked);
    connect(ui->btnExportPdf, &QPushButton::clicked, this, &Report::onExportPdf);
    connect(ui->viewModeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &Report::onViewModeChanged);

    // Draw initial empty charts
    drawPieChart();

    // Language change
    auto *lm = LanguageManager::instance();
    connect(lm, &LanguageManager::languageChanged, this, [this, lm](const QString &) {
        ui->lblTitle->setText(lm->tr("reports"));
        ui->btnExportPdf->setText("  " + lm->tr("export_pdf"));
        ui->btnSearch->setText(lm->tr("search"));
        ui->lblPieTitle->setText(lm->tr("good_vs_bad"));
        ui->lblBarTitle->setText(lm->tr("session_comparison"));
    });
}

Report::~Report() { delete ui; }

void Report::setReportData(int total, int good, int bad,
                           float confGood, float confBad,
                           const QString &, const QString &)
{
    totalDetected = total;
    goodCount = good;
    badCount = bad;

    ui->lblSumTotal->setText(QString::number(total));
    ui->lblSumGood->setText(QString::number(good));
    ui->lblSumBad->setText(QString::number(bad));

    double eff = (total > 0) ? (100.0 * good / total) : 0.0;
    ui->lblSumEff->setText(QString::number(eff, 'f', 1) + "%");

    drawPieChart();
}

void Report::onViewModeChanged(int) { loadDateWiseData(); }
void Report::onFilterClicked() { loadDateWiseData(); }

void Report::loadDateWiseData()
{
    if (!app || app->currentUserId <= 0) return;

    QString start = ui->dateFrom->date().toString("yyyy-MM-dd");
    QString end = ui->dateTo->date().toString("yyyy-MM-dd");
    auto sessions = app->m_db.getSessionsByDateRange(app->currentUserId, start, end);

    ui->sessionsTable->setRowCount(0);
    int totalGood = 0, totalBad = 0;

    for (const auto &s : sessions) {
        int r = ui->sessionsTable->rowCount();
        ui->sessionsTable->insertRow(r);

        int sessionId = s["id"].toInt();
        ui->sessionsTable->setItem(r, 0, new QTableWidgetItem(s["id"]));
        ui->sessionsTable->setItem(r, 1, new QTableWidgetItem(s["date"]));
        ui->sessionsTable->setItem(r, 2, new QTableWidgetItem(s["start"]));
        ui->sessionsTable->setItem(r, 3, new QTableWidgetItem(s["end"]));

        int secs = s["total_seconds"].toInt();
        ui->sessionsTable->setItem(r, 4, new QTableWidgetItem(
            QString("%1:%2:%3").arg(secs/3600,2,10,QChar('0'))
                .arg((secs%3600)/60,2,10,QChar('0')).arg(secs%60,2,10,QChar('0'))));

        auto *statusItem = new QTableWidgetItem(s["status"]);
        statusItem->setForeground(s["status"] == "COMPLETED" ? QColor("#16a34a") : QColor("#f59e0b"));
        ui->sessionsTable->setItem(r, 5, statusItem);

        auto results = app->m_db.getAIResultsForSession(sessionId);
        int g = 0, b = 0;
        for (const auto &res : results) {
            g += res["good"].toInt();
            b += res["bad"].toInt();
        }
        totalGood += g;
        totalBad += b;
        ui->sessionsTable->setItem(r, 6, new QTableWidgetItem(QString("%1 / %2").arg(g).arg(b)));
    }

    int total = totalGood + totalBad;
    ui->lblSumTotal->setText(QString::number(total));
    ui->lblSumGood->setText(QString::number(totalGood));
    ui->lblSumBad->setText(QString::number(totalBad));
    double eff = (total > 0) ? (100.0 * totalGood / total) : 0.0;
    ui->lblSumEff->setText(QString::number(eff, 'f', 1) + "%");

    goodCount = totalGood;
    badCount = totalBad;
    totalDetected = total;
    drawPieChart();
    drawBarChart(sessions);
}

void Report::drawPieChart()
{
    auto *series = new QPieSeries;
    if (goodCount > 0 || badCount > 0) {
        auto *goodSlice = series->append("Good [" + QString::number(goodCount) + "]", goodCount);
        goodSlice->setColor(QColor("#16a34a"));
        goodSlice->setLabelVisible(true);
        goodSlice->setLabelColor(QColor("#16a34a"));

        auto *badSlice = series->append("Bad [" + QString::number(badCount) + "]", badCount);
        badSlice->setColor(QColor("#dc2626"));
        badSlice->setLabelVisible(true);
        badSlice->setLabelColor(QColor("#dc2626"));
    } else {
        series->append("No Data", 1)->setColor(QColor("#94a3b8"));
    }

    auto *chart = new QChart;
    chart->addSeries(series);
    chart->setAnimationOptions(QChart::SeriesAnimations);
    chart->legend()->setVisible(true);
    chart->legend()->setAlignment(Qt::AlignBottom);
    chart->setMargins(QMargins(5, 5, 5, 5));
    chart->setBackgroundVisible(false);

    bool isDark = ThemeManager::instance()->currentTheme() == "Dark";
    chart->setTitleBrush(QBrush(isDark ? Qt::white : Qt::black));
    chart->legend()->setLabelColor(isDark ? Qt::white : Qt::black);
    pieChartView->setChart(chart);
}

void Report::drawBarChart(const QList<QMap<QString,QString>> &sessions)
{
    auto *goodSet = new QBarSet("Good");
    auto *badSet = new QBarSet("Bad");
    goodSet->setColor(QColor("#16a34a"));
    badSet->setColor(QColor("#dc2626"));

    QStringList cats;
    for (const auto &s : sessions) {
        int sessionId = s["id"].toInt();
        auto results = app->m_db.getAIResultsForSession(sessionId);
        int g = 0, b = 0;
        for (const auto &res : results) {
            g += res["good"].toInt();
            b += res["bad"].toInt();
        }
        *goodSet << g;
        *badSet << b;
        cats << "S" + s["id"];
    }

    auto *series = new QBarSeries;
    series->append(goodSet);
    series->append(badSet);

    auto *chart = new QChart;
    chart->addSeries(series);
    chart->setAnimationOptions(QChart::SeriesAnimations);

    auto *axisX = new QBarCategoryAxis;
    axisX->append(cats);
    chart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);

    auto *axisY = new QValueAxis;
    axisY->setLabelFormat("%d");
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);

    chart->legend()->setVisible(true);
    chart->legend()->setAlignment(Qt::AlignBottom);
    chart->setMargins(QMargins(5, 5, 5, 5));
    chart->setBackgroundVisible(false);

    bool isDark = ThemeManager::instance()->currentTheme() == "Dark";
    chart->setTitleBrush(QBrush(isDark ? Qt::white : Qt::black));
    chart->legend()->setLabelColor(isDark ? Qt::white : Qt::black);
    axisX->setLabelsColor(isDark ? Qt::white : Qt::black);
    axisY->setLabelsColor(isDark ? Qt::white : Qt::black);
    barChartView->setChart(chart);
}

void Report::onExportPdf()
{
    QString fileName = QFileDialog::getSaveFileName(this, "Export PDF", "inspection_report.pdf", "PDF Files (*.pdf)");
    if (fileName.isEmpty()) return;

    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(fileName);
    printer.setPageSize(QPageSize(QPageSize::A4));
    printer.setPageMargins(QMarginsF(15, 15, 15, 15), QPageLayout::Millimeter);

    QPainter painter;
    if (!painter.begin(&printer)) {
        QMessageBox::warning(this, "Error", "Failed to create PDF file.");
        return;
    }

    int pageWidth = printer.pageRect(QPrinter::DevicePixel).width();
    int pageHeight = printer.pageRect(QPrinter::DevicePixel).height();
    int y = 0;
    int lineH = 55;
    int sectionGap = 40;

    // ── Helper lambda: check page break ──
    auto checkPageBreak = [&](int neededHeight) {
        if (y + neededHeight > pageHeight - 80) {
            printer.newPage();
            y = 0;
        }
    };

    // ══════════ COMPANY HEADER ══════════
    // Logo
    QPixmap logo(":/images/ishitva.png");
    if (!logo.isNull()) {
        int logoH = 140;
        int logoW = logoH * logo.width() / logo.height();
        painter.drawPixmap((pageWidth - logoW) / 2, y, logoW, logoH, logo);
        y += logoH + 10;
    }

    // Company name
    painter.setFont(QFont("Segoe UI", 11, QFont::Bold));
    painter.setPen(QColor("#e65100"));
    painter.drawText(0, y, pageWidth, lineH, Qt::AlignCenter, "ISHITVA - We SORT to Create VALUE");
    y += lineH;

    // Divider line
    painter.setPen(QPen(QColor("#e2e8f0"), 3));
    painter.drawLine(40, y, pageWidth - 40, y);
    y += 20;

    // ══════════ REPORT TITLE ══════════
    painter.setPen(Qt::black);
    painter.setFont(QFont("Segoe UI", 22, QFont::Bold));
    painter.drawText(0, y, pageWidth, lineH * 2, Qt::AlignCenter,
                     LanguageManager::instance()->tr("report_title"));
    y += lineH * 2;

    // Date range
    painter.setFont(QFont("Segoe UI", 11));
    painter.setPen(QColor("#64748b"));
    painter.drawText(0, y, pageWidth, lineH, Qt::AlignCenter,
                     QString("Date Range: %1  to  %2")
                     .arg(ui->dateFrom->date().toString("yyyy-MM-dd"))
                     .arg(ui->dateTo->date().toString("yyyy-MM-dd")));
    y += lineH + sectionGap;

    // ══════════ SUMMARY SECTION ══════════
    checkPageBreak(lineH * 6);
    painter.setPen(Qt::black);
    painter.setFont(QFont("Segoe UI", 15, QFont::Bold));
    painter.drawText(40, y, pageWidth - 80, lineH, Qt::AlignLeft, "Summary");
    y += lineH + 5;

    // Summary box background
    painter.setPen(QPen(QColor("#e2e8f0"), 2));
    painter.setBrush(QColor("#f8fafc"));
    painter.drawRoundedRect(40, y, pageWidth - 80, lineH * 4 + 20, 12, 12);
    painter.setBrush(Qt::NoBrush);
    painter.setPen(Qt::black);

    double eff = (totalDetected > 0) ? (100.0 * goodCount / totalDetected) : 0.0;
    painter.setFont(QFont("Segoe UI", 11));
    QStringList summaryLines = {
        QString("Total Inspections:     %1").arg(totalDetected),
        QString("Good Items:            %1").arg(goodCount),
        QString("Bad Items:             %1").arg(badCount),
        QString("Sorting Efficiency:    %1%").arg(QString::number(eff, 'f', 1))
    };
    for (const auto &line : summaryLines) {
        painter.drawText(80, y + 10, pageWidth - 160, lineH, Qt::AlignLeft | Qt::AlignVCenter, line);
        y += lineH;
    }
    y += 30 + sectionGap;

    // ══════════ PIE CHART ══════════
    if (pieChartView && pieChartView->chart()) {
        checkPageBreak(lineH + 500);
        painter.setPen(Qt::black);
        painter.setFont(QFont("Segoe UI", 14, QFont::Bold));
        painter.drawText(40, y, pageWidth - 80, lineH, Qt::AlignLeft, "Good vs Bad Distribution");
        y += lineH + 10;
        QPixmap piePixmap = pieChartView->grab();
        int chartW = pageWidth * 2 / 5;
        int chartH = chartW * piePixmap.height() / piePixmap.width();
        painter.drawPixmap((pageWidth - chartW) / 2, y, chartW, chartH, piePixmap);
        y += chartH + sectionGap;
    }

    // ══════════ BAR CHART ══════════
    if (barChartView && barChartView->chart()) {
        checkPageBreak(lineH + 500);
        painter.setPen(Qt::black);
        painter.setFont(QFont("Segoe UI", 14, QFont::Bold));
        painter.drawText(40, y, pageWidth - 80, lineH, Qt::AlignLeft, "Session Comparison");
        y += lineH + 10;
        QPixmap barPixmap = barChartView->grab();
        int chartW = pageWidth * 3 / 5;
        int chartH = chartW * barPixmap.height() / barPixmap.width();
        painter.drawPixmap((pageWidth - chartW) / 2, y, chartW, chartH, barPixmap);
        y += chartH + sectionGap;
    }

    // ══════════ SESSION TABLE ══════════
    int rowCount = ui->sessionsTable->rowCount();
    int colCount = ui->sessionsTable->columnCount();

    if (rowCount > 0) {
        int tableRowH = 45;
        int tableHeaderH = 50;
        checkPageBreak(tableHeaderH + tableRowH * qMin(rowCount, 3) + lineH);

        painter.setPen(Qt::black);
        painter.setFont(QFont("Segoe UI", 14, QFont::Bold));
        painter.drawText(40, y, pageWidth - 80, lineH, Qt::AlignLeft, "Session Details");
        y += lineH + 10;

        int tableWidth = pageWidth - 80;
        int colW = tableWidth / colCount;
        int tableX = 40;

        // Header
        painter.setFont(QFont("Segoe UI", 9, QFont::Bold));
        painter.setPen(Qt::white);
        painter.setBrush(QColor("#2563eb"));
        painter.drawRoundedRect(tableX, y, tableWidth, tableHeaderH, 6, 6);
        for (int c = 0; c < colCount; ++c) {
            QTableWidgetItem *headerItem = ui->sessionsTable->horizontalHeaderItem(c);
            QString headerText = headerItem ? headerItem->text() : "";
            painter.drawText(tableX + c * colW + 8, y, colW - 16, tableHeaderH,
                           Qt::AlignLeft | Qt::AlignVCenter, headerText);
        }
        y += tableHeaderH;
        painter.setBrush(Qt::NoBrush);

        // Rows
        painter.setFont(QFont("Segoe UI", 9));
        for (int r = 0; r < rowCount; ++r) {
            checkPageBreak(tableRowH + 20);

            // Alternate row colors
            if (r % 2 == 0) {
                painter.setPen(Qt::NoPen);
                painter.setBrush(QColor("#f1f5f9"));
                painter.drawRect(tableX, y, tableWidth, tableRowH);
                painter.setBrush(Qt::NoBrush);
            }

            painter.setPen(Qt::black);
            for (int c = 0; c < colCount; ++c) {
                QTableWidgetItem *item = ui->sessionsTable->item(r, c);
                QString text = item ? item->text() : "";
                painter.drawText(tableX + c * colW + 8, y, colW - 16, tableRowH,
                               Qt::AlignLeft | Qt::AlignVCenter, text);
            }
            y += tableRowH;
        }

        // Table border
        painter.setPen(QPen(QColor("#e2e8f0"), 2));
        painter.drawRoundedRect(tableX, y - rowCount * tableRowH - tableHeaderH,
                               tableWidth, tableHeaderH + rowCount * tableRowH, 6, 6);
        y += sectionGap;
    }

    // ══════════ FOOTER ══════════
    painter.setPen(QColor("#64748b"));
    painter.setFont(QFont("Segoe UI", 8));
    int footerY = pageHeight - 60;
    painter.drawLine(40, footerY - 10, pageWidth - 40, footerY - 10);
    painter.drawText(0, footerY, pageWidth, 40, Qt::AlignCenter,
                     "Generated on: " + QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss") +
                     "  |  Food Inspection System  |  ISHITVA");

    painter.end();
    QMessageBox::information(this, "PDF Export", "Report exported to:\n" + fileName);
}
