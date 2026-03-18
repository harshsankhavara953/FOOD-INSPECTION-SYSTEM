#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QString>
#include <QList>
#include <QMap>
#include <QSqlDatabase>

class DatabaseManager
{
public:
    DatabaseManager();
    ~DatabaseManager();

    bool openDatabase(const QString &path);
    void closeDatabase();

    // Auth
    bool checkLogin(const QString &username, const QString &passwordHash);
    int  getUserId(const QString &username, const QString &passwordHash);

    // Sessions
    int  createSession(int userId, const QString &date, const QString &startTime);
    bool endSession(int sessionId, const QString &endTime, int totalSeconds);
    QList<QMap<QString,QString>> getSessionsByDateRange(int userId, const QString &startDate, const QString &endDate);
    QList<QMap<QString,QString>> getAllSessions(int userId);

    // AI Inspection Results
    bool insertAIResult(int sessionId, const QString &category, const QString &foodName,
                        int total, int good, int bad, double confGood, double confBad);
    QList<QMap<QString,QString>> getAIResultsForSession(int sessionId);
    QList<QMap<QString,QString>> getAllAIResults(int userId);

    // Logs
    bool insertLog(int userId, const QString &action, const QString &status, const QString &message);
    QList<QMap<QString,QString>> getLogs(int userId = -1);
    QList<QMap<QString,QString>> getLogsByDateRange(int userId, const QString &startDate, const QString &endDate);

    // Summary stats
    int getTotalSessions(int userId);
    int getTotalGoodCount(int userId);
    int getTotalBadCount(int userId);

private:
    QSqlDatabase db;
    QString m_connectionName;

    bool createUserTable();
    bool createSessionTable();
    bool createAIInspectionTable();
    bool createLogTable();
    bool insertDefaultUser();
};

#endif // DATABASEMANAGER_H
