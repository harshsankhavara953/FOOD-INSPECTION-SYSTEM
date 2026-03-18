#include "dashboard.h"
#include "ui_dashboard.h"
#include "applicationmanager.h"
#include "languagemanager.h"

Dashboard::Dashboard(ApplicationManager *appManager, QWidget *parent)
    : QWidget(parent), ui(new Ui::Dashboard), app(appManager)
{
    ui->setupUi(this);

    // Language change
    auto *lm = LanguageManager::instance();
    connect(lm, &LanguageManager::languageChanged, this, [this, lm](const QString &) {
        ui->lblWelcome->setText(lm->tr("welcome_message"));
        ui->lblDashSubtitle->setText(lm->tr("dashboard"));
        ui->lblCardTitleSessions->setText(lm->tr("total_sessions"));
        ui->lblCardTitleGood->setText(lm->tr("good_items"));
        ui->lblCardTitleBad->setText(lm->tr("bad_items"));
        ui->lblCardTitleEff->setText(lm->tr("sorting_efficiency"));
        ui->lblActivityTitle->setText(lm->tr("last_activity"));
        ui->lblActivityText->setText(lm->tr("no_data"));
    });
}

Dashboard::~Dashboard() { delete ui; }

void Dashboard::refreshStats()
{
    if (!app) return;

    int sessions = app->m_db.getTotalSessions(app->currentUserId);
    int good = app->m_db.getTotalGoodCount(app->currentUserId);
    int bad = app->m_db.getTotalBadCount(app->currentUserId);

    ui->lblValSessions->setText(QString::number(sessions));
    ui->lblValGood->setText(QString::number(good));
    ui->lblValBad->setText(QString::number(bad));

    int total = good + bad;
    double efficiency = (total > 0) ? (100.0 * good / total) : 0.0;
    ui->lblValEfficiency->setText(QString::number(efficiency, 'f', 1) + "%");
}
