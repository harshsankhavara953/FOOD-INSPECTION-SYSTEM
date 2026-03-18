#ifndef HOME_H
#define HOME_H

#include <QWidget>
#include <QTimer>
#include <QElapsedTimer>

namespace Ui { class Home; }
class ApplicationManager;
class DatabaseWorker;

struct AIResult {
    QString foodName;
    QString category;
    bool    isGood;
    float   confidence;
};
Q_DECLARE_METATYPE(AIResult)

class Home : public QWidget
{
    Q_OBJECT

public:
    explicit Home(ApplicationManager *appManager, QWidget *parent = nullptr);
    ~Home();

    int  getTotalCount()   const { return totalDetected; }
    int  getGoodCount()    const { return goodCount; }
    int  getBadCount()     const { return badCount; }
    float getAvgConfGood() const { return (goodCount > 0) ? (sumConfGood / goodCount) : 0.0f; }
    float getAvgConfBad()  const { return (badCount > 0) ? (sumConfBad / badCount) : 0.0f; }
    QString getLastFoodName() const { return lastFoodName; }
    QString getLastCategory() const { return lastCategory; }

    void setDatabaseWorker(DatabaseWorker *worker) { m_dbWorker = worker; }
    bool sessionRunning = false;

signals:
    void createSessionRequested(int userId, const QString &date, const QString &startTime);
    void endSessionRequested(int sessionId, const QString &endTime, int totalSeconds);
    void insertAIResultRequested(int sessionId, const QString &category, const QString &foodName,
                                int total, int good, int bad, double confGood, double confBad);
    void navigateToLogs();
    void navigateToHardware();

public slots:
    void onStartClicked();
    void onStopClicked();
    void handleSessionCreated(int sessionId);
    void handleSessionEnded(bool success);
    void handleAIResultInserted(bool success);
    void handleLogout();

private:
    Ui::Home *ui;
    ApplicationManager *app;
    DatabaseWorker *m_dbWorker = nullptr;

    QTimer *simulationTimer;
    QTimer *sessionTimer;
    QElapsedTimer elapsedTimer;

    int totalDetected = 0;
    int goodCount = 0;
    int badCount = 0;
    float sumConfGood = 0.0f;
    float sumConfBad = 0.0f;
    QString lastFoodName = "--";
    QString lastCategory = "--";
    int m_currentSessionId = -1;

    void resetCounters();
    void simulateDetection();
    void updateSessionTimeDisplay();
};

#endif // HOME_H
