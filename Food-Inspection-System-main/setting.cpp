#include "setting.h"
#include "ui_setting.h"
#include "applicationmanager.h"
#include "languagemanager.h"
#include <QDebug>

Setting::Setting(ApplicationManager *appManager, QWidget *parent)
    : QWidget(parent), ui(new Ui::Setting), app(appManager)
{
    ui->setupUi(this);

    appSettings = new QSettings("IRS", "FoodInspectionAI", this);

    // Set initial theme button state
    QString currentTheme = ThemeManager::instance()->currentTheme();
    if (currentTheme == "Light") {
        ui->btnLight->setStyleSheet("background-color:#16a34a;color:white;font-size:15px;font-weight:700;border-radius:10px;");
        ui->btnDark->setStyleSheet("font-size:15px;font-weight:700;");
    } else {
        ui->btnDark->setStyleSheet("background-color:#16a34a;color:white;font-size:15px;font-weight:700;border-radius:10px;");
        ui->btnLight->setStyleSheet("font-size:15px;font-weight:700;");
    }

    // Set initial language
    QString savedLang = appSettings->value("Language", "en").toString();
    ui->languageCombo->setCurrentIndex(savedLang == "hi" ? 1 : 0);

    // Theme buttons
    connect(ui->btnLight, &QPushButton::clicked, this, [this]() {
        ThemeManager::instance()->applyTheme("Light");
        appSettings->setValue("Appearance/Theme", "Light");
        ui->btnLight->setStyleSheet("background-color:#16a34a;color:white;font-size:15px;font-weight:700;border-radius:10px;");
        ui->btnDark->setStyleSheet("font-size:15px;font-weight:700;");
        emit themeChanged("Light");
    });

    connect(ui->btnDark, &QPushButton::clicked, this, [this]() {
        ThemeManager::instance()->applyTheme("Dark");
        appSettings->setValue("Appearance/Theme", "Dark");
        ui->btnDark->setStyleSheet("background-color:#16a34a;color:white;font-size:15px;font-weight:700;border-radius:10px;");
        ui->btnLight->setStyleSheet("font-size:15px;font-weight:700;");
        emit themeChanged("Dark");
    });

    // Language combo
    connect(ui->languageCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int index) {
        QString langCode = (index == 1) ? "hi" : "en";
        LanguageManager::instance()->setLanguage(langCode);
        appSettings->setValue("Language", langCode);
        emit languageChanged(langCode);
    });

    // Language change UI update
    auto *lm = LanguageManager::instance();
    connect(lm, &LanguageManager::languageChanged, this, [this, lm](const QString &) {
        ui->lblTitle->setText(lm->tr("settings"));
        ui->lblThemeTitle->setText("🎨  " + lm->tr("theme"));
        ui->lblLangTitle->setText("🌐  " + lm->tr("language"));
        ui->btnLight->setText("☀  " + lm->tr("light"));
        ui->btnDark->setText("🌙  " + lm->tr("dark"));
    });
}

Setting::~Setting() { delete ui; }
