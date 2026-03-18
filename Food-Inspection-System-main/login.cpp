#include "login.h"
#include "ui_login.h"
#include "languagemanager.h"
#include <QMessageBox>
#include <QCryptographicHash>

Login::Login(DatabaseManager *dbManager, QWidget *parent)
    : QWidget(parent), ui(new Ui::Login), m_db(dbManager)
{
    ui->setupUi(this);

    // Connect signals
    connect(ui->loginButton, &QPushButton::clicked, this, &Login::onLoginClicked);
    connect(ui->passwordLineEdit, &QLineEdit::returnPressed, this, &Login::onLoginClicked);
    connect(ui->usernameLineEdit, &QLineEdit::returnPressed, this, [this]() {
        ui->passwordLineEdit->setFocus();
    });

    // Language change support
    auto *lm = LanguageManager::instance();
    connect(lm, &LanguageManager::languageChanged, this, [this, lm](const QString &) {
        ui->lblTitle->setText(lm->tr("app_title"));
        ui->lblSubtitle->setText(lm->tr("login_title"));
        ui->lblUsername->setText(lm->tr("username"));
        ui->lblPassword->setText(lm->tr("password"));
        ui->usernameLineEdit->setPlaceholderText(lm->tr("username"));
        ui->passwordLineEdit->setPlaceholderText(lm->tr("password"));
        ui->loginButton->setText("  " + lm->tr("login_button"));
    });
}

Login::~Login() { delete ui; }

void Login::onLoginClicked()
{
    QString username = ui->usernameLineEdit->text().trimmed();
    QString password = ui->passwordLineEdit->text();

    if (username.isEmpty() || password.isEmpty()) {
        QMessageBox::warning(this, "Login", "Please enter both username and password.");
        return;
    }

    QString passwordHash = QString(QCryptographicHash::hash(
        password.toUtf8(), QCryptographicHash::Sha256).toHex());

    emit loginCheckRequested(username, passwordHash);
}

void Login::handleLoginCheckResult(bool success, int userId)
{
    if (success) {
        emit loginSuccess(userId);
    } else {
        QMessageBox::warning(this, "Login",
                             LanguageManager::instance()->tr("login_error"));
    }
}

void Login::clearFields()
{
    ui->usernameLineEdit->clear();
    ui->passwordLineEdit->clear();
    ui->usernameLineEdit->setFocus();
}
