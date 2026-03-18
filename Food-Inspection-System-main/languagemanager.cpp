#include "languagemanager.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDebug>
#include <QCoreApplication>
#include <QDir>

LanguageManager* LanguageManager::m_instance = nullptr;

LanguageManager::LanguageManager()
    : QObject(nullptr), m_currentLang("en")
{
    loadTranslationsFromFile("en");
}

LanguageManager::~LanguageManager() {}

LanguageManager* LanguageManager::instance()
{
    if (!m_instance)
        m_instance = new LanguageManager();
    return m_instance;
}

void LanguageManager::setLanguage(const QString &langCode)
{
    if (m_currentLang == langCode) return;
    loadTranslationsFromFile(langCode);
    m_currentLang = langCode;
    emit languageChanged(langCode);
}

QString LanguageManager::currentLanguage() const
{
    return m_currentLang;
}

QString LanguageManager::tr(const QString &key) const
{
    if (m_translations.contains(key))
        return m_translations.value(key).toString();
    return key; // fallback: return key itself
}

void LanguageManager::loadTranslationsFromFile(const QString &langCode)
{
    // Try multiple paths to find the translations file
    QStringList searchPaths;
    searchPaths << QCoreApplication::applicationDirPath() + "/translations/" + langCode + ".json"
                << QDir::currentPath() + "/translations/" + langCode + ".json"
                << "translations/" + langCode + ".json";

    // Also try relative to the source directory (for development)
    QString srcDir = QString(__FILE__);
    srcDir = srcDir.left(srcDir.lastIndexOf('/'));
    if (srcDir.isEmpty()) srcDir = srcDir.left(srcDir.lastIndexOf('\\'));
    searchPaths << srcDir + "/translations/" + langCode + ".json";

    for (const QString &filePath : searchPaths) {
        QFile file(filePath);
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QByteArray data = file.readAll();
            file.close();

            QJsonDocument doc = QJsonDocument::fromJson(data);
            if (!doc.isNull() && doc.isObject()) {
                m_translations = doc.object();
                qDebug() << "Loaded translations from:" << filePath << "(" << m_translations.size() << "keys)";
                return;
            }
        }
    }
    qDebug() << "WARNING: Could not load translations for language:" << langCode;
}
