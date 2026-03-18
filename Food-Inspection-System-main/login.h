#ifndef LOGIN_H
#define LOGIN_H

#include <QWidget>
#include <QLineEdit>
#include "databasemanager.h"

namespace Ui { class Login; }

class Login : public QWidget
{
    Q_OBJECT

public:
    explicit Login(DatabaseManager *dbManager, QWidget *parent = nullptr);
    ~Login();
    void clearFields();
    void handleLoginCheckResult(bool success, int userId);

signals:
    void loginSuccess(int userId);
    void loginCheckRequested(const QString &username, const QString &passwordHash);

private slots:
    void onLoginClicked();

private:
    Ui::Login *ui;
    DatabaseManager *m_db;
};

#endif // LOGIN_H
