#ifndef REPORT_H
#define REPORT_H

#include <QWidget>
#include <QtCharts>

namespace Ui { class Report; }
class ApplicationManager;

class Report : public QWidget
{
    Q_OBJECT

public:
    explicit Report(ApplicationManager *appManager, QWidget *parent = nullptr);
    ~Report();
    void setReportData(int total, int good, int bad,
                       float avgConfGood, float avgConfBad,
                       const QString &foodName, const QString &category);

signals:
    void goBackHome();

private slots:
    void onViewModeChanged(int index);
    void onFilterClicked();
    void onExportPdf();
    void loadDateWiseData();

private:
    Ui::Report *ui;
    ApplicationManager *app;
    QChartView *pieChartView;
    QChartView *barChartView;

    int totalDetected = 0;
    int goodCount = 0;
    int badCount = 0;

    void drawPieChart();
    void drawBarChart(const QList<QMap<QString,QString>> &sessions);
};

#endif // REPORT_H
