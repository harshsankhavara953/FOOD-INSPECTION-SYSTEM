#include "databaseworker.h"
#include <QDebug>

DatabaseWorker::DatabaseWorker(DatabaseManager *db, QObject *parent)
    : QObject(parent), m_db(db) {}

DatabaseWorker::~DatabaseWorker() {}

void DatabaseWorker::checkLoginAsync(const QString &username, const QString &passwordHash)
{
    int userId = m_db->getUserId(username, passwordHash);
    emit loginCheckResult(userId > 0, userId);
}

void DatabaseWorker::createSessionAsync(int userId, const QString &date, const QString &startTime)
{
    int sessionId = m_db->createSession(userId, date, startTime);
    emit sessionCreated(sessionId);
}

void DatabaseWorker::endSessionAsync(int sessionId, const QString &endTime, int totalSeconds)
{
    bool ok = m_db->endSession(sessionId, endTime, totalSeconds);
    emit sessionEnded(ok);
}

void DatabaseWorker::insertAIResultAsync(int sessionId, const QString &category, const QString &foodName,
                                        int total, int good, int bad, double confGood, double confBad)
{
    bool ok = m_db->insertAIResult(sessionId, category, foodName, total, good, bad, confGood, confBad);
    emit aiResultInserted(ok);
}

void DatabaseWorker::getAIResultsAsync(int sessionId)
{
    auto results = m_db->getAIResultsForSession(sessionId);
    emit aiResultsRetrieved(results);
}

void DatabaseWorker::insertLogAsync(int userId, const QString &action, const QString &status, const QString &message)
{
    bool ok = m_db->insertLog(userId, action, status, message);
    emit logInserted(ok);
}

void DatabaseWorker::getLogsAsync(int userId)
{
    auto logs = m_db->getLogs(userId);
    emit logsRetrieved(logs);
}

void DatabaseWorker::getLogsByDateRangeAsync(int userId, const QString &startDate, const QString &endDate)
{
    auto logs = m_db->getLogsByDateRange(userId, startDate, endDate);
    emit logsRetrieved(logs);
}

void DatabaseWorker::getSessionsByDateRangeAsync(int userId, const QString &startDate, const QString &endDate)
{
    auto sessions = m_db->getSessionsByDateRange(userId, startDate, endDate);
    emit sessionsByDateRetrieved(sessions);
}

void DatabaseWorker::getAllSessionsAsync(int userId)
{
    auto sessions = m_db->getAllSessions(userId);
    emit allSessionsRetrieved(sessions);
}

void DatabaseWorker::getAllAIResultsAsync(int userId)
{
    auto results = m_db->getAllAIResults(userId);
    emit allAIResultsRetrieved(results);
}
