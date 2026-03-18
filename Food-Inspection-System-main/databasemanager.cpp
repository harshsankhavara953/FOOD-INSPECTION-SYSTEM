#include "databasemanager.h"
#include <QDebug>
#include <QSqlQuery>
#include <QSqlError>
#include <QCryptographicHash>
#include <QUuid>

DatabaseManager::DatabaseManager() {}

DatabaseManager::~DatabaseManager() { closeDatabase(); }

bool DatabaseManager::openDatabase(const QString &path)
{
    m_connectionName = "FoodInspection_" + QUuid::createUuid().toString();
    db = QSqlDatabase::addDatabase("QSQLITE", m_connectionName);
    db.setDatabaseName(path);

    if (!db.open()) {
        qDebug() << "Cannot open database:" << db.lastError().text();
        return false;
    }
    qDebug() << "Database opened:" << path;

    // Enable WAL mode for better concurrency
    QSqlQuery pragma(db);
    pragma.exec("PRAGMA journal_mode=WAL;");
    pragma.exec("PRAGMA foreign_keys=ON;");

    bool ok = createUserTable() && createSessionTable()
              && createAIInspectionTable() && createLogTable();
    if (ok) insertDefaultUser();
    return ok;
}

void DatabaseManager::closeDatabase()
{
    if (db.isOpen()) {
        db.close();
    }
}

bool DatabaseManager::createUserTable()
{
    QSqlQuery q(db);
    bool ok = q.exec(
        "CREATE TABLE IF NOT EXISTS users ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "username TEXT UNIQUE NOT NULL,"
        "password_hash TEXT NOT NULL);"
    );
    if (!ok) qDebug() << "createUserTable:" << q.lastError().text();
    return ok;
}

bool DatabaseManager::createSessionTable()
{
    QSqlQuery q(db);
    bool ok = q.exec(
        "CREATE TABLE IF NOT EXISTS sessions ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "user_id INTEGER NOT NULL,"
        "session_date TEXT,"
        "start_time TEXT,"
        "end_time TEXT,"
        "total_time_seconds INTEGER DEFAULT 0,"
        "status TEXT DEFAULT 'ACTIVE',"
        "FOREIGN KEY(user_id) REFERENCES users(id));"
    );
    if (!ok) qDebug() << "createSessionTable:" << q.lastError().text();
    return ok;
}

bool DatabaseManager::createAIInspectionTable()
{
    QSqlQuery q(db);
    bool ok = q.exec(
        "CREATE TABLE IF NOT EXISTS ai_inspection_results ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "session_id INTEGER NOT NULL,"
        "food_category TEXT,"
        "food_name TEXT,"
        "total_count INTEGER DEFAULT 0,"
        "good_count INTEGER DEFAULT 0,"
        "bad_count INTEGER DEFAULT 0,"
        "avg_confidence_good REAL DEFAULT 0.0,"
        "avg_confidence_bad REAL DEFAULT 0.0,"
        "detected_at DATETIME DEFAULT CURRENT_TIMESTAMP,"
        "FOREIGN KEY(session_id) REFERENCES sessions(id));"
    );
    if (!ok) qDebug() << "createAIInspectionTable:" << q.lastError().text();
    return ok;
}

bool DatabaseManager::createLogTable()
{
    QSqlQuery q(db);
    bool ok = q.exec(
        "CREATE TABLE IF NOT EXISTS logs ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "user_id INTEGER NOT NULL,"
        "action TEXT,"
        "status TEXT,"
        "message TEXT,"
        "timestamp DATETIME DEFAULT CURRENT_TIMESTAMP,"
        "FOREIGN KEY(user_id) REFERENCES users(id));"
    );
    if (!ok) qDebug() << "createLogTable:" << q.lastError().text();
    return ok;
}

bool DatabaseManager::insertDefaultUser()
{
    // Check if admin exists
    QSqlQuery check(db);
    check.prepare("SELECT id FROM users WHERE username = ?;");
    check.addBindValue("admin");
    check.exec();
    if (check.next()) return true; // already exists

    QString hash = QString(QCryptographicHash::hash(
        QByteArray("admin123"), QCryptographicHash::Sha256).toHex());

    QSqlQuery q(db);
    q.prepare("INSERT INTO users (username, password_hash) VALUES (?, ?);");
    q.addBindValue("admin");
    q.addBindValue(hash);
    bool ok = q.exec();
    if (ok) qDebug() << "Default admin user created (admin / admin123)";
    else qDebug() << "insertDefaultUser failed:" << q.lastError().text();
    return ok;
}

bool DatabaseManager::checkLogin(const QString &username, const QString &passwordHash)
{
    QSqlQuery q(db);
    q.prepare("SELECT id FROM users WHERE username = ? AND password_hash = ?;");
    q.addBindValue(username);
    q.addBindValue(passwordHash);
    if (!q.exec()) return false;
    return q.next();
}

int DatabaseManager::getUserId(const QString &username, const QString &passwordHash)
{
    QSqlQuery q(db);
    q.prepare("SELECT id FROM users WHERE username = ? AND password_hash = ?;");
    q.addBindValue(username);
    q.addBindValue(passwordHash);
    if (!q.exec() || !q.next()) return -1;
    return q.value(0).toInt();
}

int DatabaseManager::createSession(int userId, const QString &date, const QString &startTime)
{
    QSqlQuery q(db);
    q.prepare("INSERT INTO sessions (user_id, session_date, start_time, status) VALUES (?, ?, ?, 'ACTIVE');");
    q.addBindValue(userId);
    q.addBindValue(date);
    q.addBindValue(startTime);
    if (!q.exec()) {
        qDebug() << "createSession failed:" << q.lastError().text();
        return -1;
    }
    int sessionId = q.lastInsertId().toInt();
    qDebug() << "createSession -> sessionId:" << sessionId;
    return sessionId;
}

bool DatabaseManager::endSession(int sessionId, const QString &endTime, int totalSeconds)
{
    QSqlQuery q(db);
    q.prepare("UPDATE sessions SET end_time = ?, total_time_seconds = ?, status = 'COMPLETED' WHERE id = ?;");
    q.addBindValue(endTime);
    q.addBindValue(totalSeconds);
    q.addBindValue(sessionId);
    bool ok = q.exec();
    if (!ok) qDebug() << "endSession failed:" << q.lastError().text();
    return ok;
}

bool DatabaseManager::insertAIResult(int sessionId, const QString &category, const QString &foodName,
                                     int total, int good, int bad, double confGood, double confBad)
{
    if (sessionId <= 0) {
        qDebug() << "insertAIResult: invalid sessionId" << sessionId;
        return false;
    }
    QSqlQuery q(db);
    q.prepare("INSERT INTO ai_inspection_results "
              "(session_id, food_category, food_name, total_count, good_count, bad_count, "
              "avg_confidence_good, avg_confidence_bad) VALUES (?, ?, ?, ?, ?, ?, ?, ?);");
    q.addBindValue(sessionId);
    q.addBindValue(category);
    q.addBindValue(foodName);
    q.addBindValue(total);
    q.addBindValue(good);
    q.addBindValue(bad);
    q.addBindValue(confGood);
    q.addBindValue(confBad);
    bool ok = q.exec();
    if (!ok) qDebug() << "insertAIResult failed:" << q.lastError().text();
    else qDebug() << "insertAIResult OK — session:" << sessionId << "food:" << foodName;
    return ok;
}

QList<QMap<QString,QString>> DatabaseManager::getAIResultsForSession(int sessionId)
{
    QList<QMap<QString,QString>> results;
    QSqlQuery q(db);
    q.prepare("SELECT food_category, food_name, total_count, good_count, bad_count, "
              "avg_confidence_good, avg_confidence_bad, detected_at "
              "FROM ai_inspection_results WHERE session_id = ? ORDER BY id ASC;");
    q.addBindValue(sessionId);
    if (!q.exec()) return results;
    while (q.next()) {
        QMap<QString,QString> row;
        row["category"]  = q.value(0).toString();
        row["food_name"] = q.value(1).toString();
        row["total"]     = q.value(2).toString();
        row["good"]      = q.value(3).toString();
        row["bad"]       = q.value(4).toString();
        row["conf_good"] = QString::number(q.value(5).toDouble(), 'f', 2);
        row["conf_bad"]  = QString::number(q.value(6).toDouble(), 'f', 2);
        row["timestamp"] = q.value(7).toString();
        results.append(row);
    }
    return results;
}

QList<QMap<QString,QString>> DatabaseManager::getAllAIResults(int userId)
{
    QList<QMap<QString,QString>> results;
    QSqlQuery q(db);
    q.prepare("SELECT a.food_category, a.food_name, a.total_count, a.good_count, a.bad_count, "
              "a.avg_confidence_good, a.avg_confidence_bad, a.detected_at, a.session_id "
              "FROM ai_inspection_results a "
              "JOIN sessions s ON a.session_id = s.id "
              "WHERE s.user_id = ? ORDER BY a.id DESC;");
    q.addBindValue(userId);
    if (!q.exec()) return results;
    while (q.next()) {
        QMap<QString,QString> row;
        row["category"]   = q.value(0).toString();
        row["food_name"]  = q.value(1).toString();
        row["total"]      = q.value(2).toString();
        row["good"]       = q.value(3).toString();
        row["bad"]        = q.value(4).toString();
        row["conf_good"]  = QString::number(q.value(5).toDouble(), 'f', 2);
        row["conf_bad"]   = QString::number(q.value(6).toDouble(), 'f', 2);
        row["timestamp"]  = q.value(7).toString();
        row["session_id"] = q.value(8).toString();
        results.append(row);
    }
    return results;
}

QList<QMap<QString,QString>> DatabaseManager::getSessionsByDateRange(int userId, const QString &startDate, const QString &endDate)
{
    QList<QMap<QString,QString>> results;
    QSqlQuery q(db);
    q.prepare("SELECT id, user_id, session_date, start_time, end_time, total_time_seconds, status "
              "FROM sessions WHERE user_id = ? AND session_date BETWEEN ? AND ? "
              "ORDER BY session_date DESC, start_time DESC;");
    q.addBindValue(userId);
    q.addBindValue(startDate);
    q.addBindValue(endDate);
    if (!q.exec()) return results;
    while (q.next()) {
        QMap<QString,QString> row;
        row["id"]            = q.value(0).toString();
        row["user_id"]       = q.value(1).toString();
        row["date"]          = q.value(2).toString();
        row["start"]         = q.value(3).toString();
        row["end"]           = q.value(4).toString();
        row["total_seconds"] = q.value(5).toString();
        row["status"]        = q.value(6).toString();
        results.append(row);
    }
    return results;
}

QList<QMap<QString,QString>> DatabaseManager::getAllSessions(int userId)
{
    QList<QMap<QString,QString>> results;
    QSqlQuery q(db);
    q.prepare("SELECT id, user_id, session_date, start_time, end_time, total_time_seconds, status "
              "FROM sessions WHERE user_id = ? ORDER BY id DESC;");
    q.addBindValue(userId);
    if (!q.exec()) return results;
    while (q.next()) {
        QMap<QString,QString> row;
        row["id"]            = q.value(0).toString();
        row["user_id"]       = q.value(1).toString();
        row["date"]          = q.value(2).toString();
        row["start"]         = q.value(3).toString();
        row["end"]           = q.value(4).toString();
        row["total_seconds"] = q.value(5).toString();
        row["status"]        = q.value(6).toString();
        results.append(row);
    }
    return results;
}

bool DatabaseManager::insertLog(int userId, const QString &action, const QString &status, const QString &message)
{
    QSqlQuery q(db);
    q.prepare("INSERT INTO logs (user_id, action, status, message) VALUES (?, ?, ?, ?);");
    q.addBindValue(userId);
    q.addBindValue(action);
    q.addBindValue(status);
    q.addBindValue(message);
    bool ok = q.exec();
    if (!ok) qDebug() << "insertLog failed:" << q.lastError().text();
    return ok;
}

QList<QMap<QString,QString>> DatabaseManager::getLogs(int userId)
{
    QList<QMap<QString,QString>> results;
    QSqlQuery q(db);
    if (userId == -1) {
        q.prepare("SELECT id, user_id, action, status, message, timestamp FROM logs ORDER BY timestamp DESC;");
    } else {
        q.prepare("SELECT id, user_id, action, status, message, timestamp FROM logs WHERE user_id = ? ORDER BY timestamp DESC;");
        q.addBindValue(userId);
    }
    if (!q.exec()) return results;
    while (q.next()) {
        QMap<QString,QString> row;
        row["id"]        = q.value(0).toString();
        row["user_id"]   = q.value(1).toString();
        row["action"]    = q.value(2).toString();
        row["status"]    = q.value(3).toString();
        row["message"]   = q.value(4).toString();
        row["timestamp"] = q.value(5).toString();
        results.append(row);
    }
    return results;
}

QList<QMap<QString,QString>> DatabaseManager::getLogsByDateRange(int userId, const QString &startDate, const QString &endDate)
{
    QList<QMap<QString,QString>> results;
    QSqlQuery q(db);
    if (userId == -1) {
        q.prepare("SELECT id, user_id, action, status, message, timestamp "
                  "FROM logs WHERE DATE(timestamp) BETWEEN ? AND ? ORDER BY timestamp DESC;");
        q.addBindValue(startDate);
        q.addBindValue(endDate);
    } else {
        q.prepare("SELECT id, user_id, action, status, message, timestamp "
                  "FROM logs WHERE user_id = ? AND DATE(timestamp) BETWEEN ? AND ? ORDER BY timestamp DESC;");
        q.addBindValue(userId);
        q.addBindValue(startDate);
        q.addBindValue(endDate);
    }
    if (!q.exec()) return results;
    while (q.next()) {
        QMap<QString,QString> row;
        row["id"]        = q.value(0).toString();
        row["user_id"]   = q.value(1).toString();
        row["action"]    = q.value(2).toString();
        row["status"]    = q.value(3).toString();
        row["message"]   = q.value(4).toString();
        row["timestamp"] = q.value(5).toString();
        results.append(row);
    }
    return results;
}

int DatabaseManager::getTotalSessions(int userId)
{
    QSqlQuery q(db);
    q.prepare("SELECT COUNT(*) FROM sessions WHERE user_id = ?;");
    q.addBindValue(userId);
    if (q.exec() && q.next()) return q.value(0).toInt();
    return 0;
}

int DatabaseManager::getTotalGoodCount(int userId)
{
    QSqlQuery q(db);
    q.prepare("SELECT COALESCE(SUM(a.good_count), 0) FROM ai_inspection_results a "
              "JOIN sessions s ON a.session_id = s.id WHERE s.user_id = ?;");
    q.addBindValue(userId);
    if (q.exec() && q.next()) return q.value(0).toInt();
    return 0;
}

int DatabaseManager::getTotalBadCount(int userId)
{
    QSqlQuery q(db);
    q.prepare("SELECT COALESCE(SUM(a.bad_count), 0) FROM ai_inspection_results a "
              "JOIN sessions s ON a.session_id = s.id WHERE s.user_id = ?;");
    q.addBindValue(userId);
    if (q.exec() && q.next()) return q.value(0).toInt();
    return 0;
}
