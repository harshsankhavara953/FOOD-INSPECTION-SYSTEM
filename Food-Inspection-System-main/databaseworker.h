#ifndef DATABASEWORKER_H
#define DATABASEWORKER_H

#include <QObject>
#include "databasemanager.h"

class DatabaseWorker : public QObject
{
    Q_OBJECT

public:
    explicit DatabaseWorker(DatabaseManager *db, QObject *parent = nullptr);
    ~DatabaseWorker();

public slots:
    void checkLoginAsync(const QString &username, const QString &passwordHash);
    void createSessionAsync(int userId, const QString &date, const QString &startTime);
    void endSessionAsync(int sessionId, const QString &endTime, int totalSeconds);
    void insertAIResultAsync(int sessionId, const QString &category, const QString &foodName,
                            int total, int good, int bad, double confGood, double confBad);
    void getAIResultsAsync(int sessionId);
    void insertLogAsync(int userId, const QString &action, const QString &status, const QString &message);
    void getLogsAsync(int userId = -1);
    void getLogsByDateRangeAsync(int userId, const QString &startDate, const QString &endDate);
    void getSessionsByDateRangeAsync(int userId, const QString &startDate, const QString &endDate);
    void getAllSessionsAsync(int userId);
    void getAllAIResultsAsync(int userId);

signals:
    void loginCheckResult(bool success, int userId);
    void sessionCreated(int sessionId);
    void sessionEnded(bool success);
    void aiResultInserted(bool success);
    void aiResultsRetrieved(QList<QMap<QString,QString>> results);
    void logInserted(bool success);
    void logsRetrieved(QList<QMap<QString,QString>> logs);
    void sessionsByDateRetrieved(QList<QMap<QString,QString>> sessions);
    void allSessionsRetrieved(QList<QMap<QString,QString>> sessions);
    void allAIResultsRetrieved(QList<QMap<QString,QString>> results);
    void errorOccurred(const QString &errorMessage);

private:
    DatabaseManager *m_db;
};

#endif // DATABASEWORKER_H
