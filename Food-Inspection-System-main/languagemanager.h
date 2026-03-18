#ifndef LANGUAGEMANAGER_H
#define LANGUAGEMANAGER_H

#include <QObject>
#include <QString>
#include <QMap>
#include <QJsonObject>

class LanguageManager : public QObject
{
    Q_OBJECT

public:
    static LanguageManager* instance();

    void setLanguage(const QString &langCode);
    QString currentLanguage() const;
    QString tr(const QString &key) const;

signals:
    void languageChanged(const QString &langCode);

private:
    LanguageManager();
    ~LanguageManager();

    static LanguageManager *m_instance;
    QString m_currentLang;
    QJsonObject m_translations;

    void loadTranslationsFromFile(const QString &langCode);
};

#endif // LANGUAGEMANAGER_H
