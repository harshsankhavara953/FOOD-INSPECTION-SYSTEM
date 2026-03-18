#ifndef SETTING_H
#define SETTING_H

#include <QWidget>
#include <QSettings>
#include <QObject>
#include <QApplication>

namespace Ui { class Setting; }
class ApplicationManager;

// ─────────────────────────────────────────────────────────────────
//  ThemeManager  ─  singleton that owns the global stylesheet
// ─────────────────────────────────────────────────────────────────
class ThemeManager : public QObject
{
    Q_OBJECT
public:
    static ThemeManager *instance()
    {
        static ThemeManager inst;
        return &inst;
    }

    QString currentTheme() const { return m_theme; }

    void loadSavedTheme()
    {
        QSettings s("IRS", "FoodInspectionAI");
        applyTheme(s.value("Appearance/Theme", "Light").toString());
    }

    void applyTheme(const QString &theme)
    {
        m_theme = theme;
        qApp->setStyleSheet(buildGlobalStyleSheet(theme));
        emit themeChanged(theme);
    }

signals:
    void themeChanged(const QString &theme);

private:
    ThemeManager() {}
    QString m_theme = "Light";

    static QString buildGlobalStyleSheet(const QString &theme)
    {
        const QString accent = "#2563eb";
        const QString accentHover = "#1d4ed8";
        const QString accentLight = "#3b82f6";

        if (theme == "Dark") {
            return QString(R"(
/* ══ DARK GLOBAL ══ */
QWidget {
    background-color: #0f172a;
    color: #e2e8f0;
    font-family: 'Segoe UI', Arial, sans-serif;
    font-size: 14px;
}
QMainWindow { background-color: #0f172a; }

QFrame#sidebarFrame {
    background-color: #1e293b;
    border-right: 1px solid #334155;
}
QFrame#sidebarFrame QPushButton {
    background-color: transparent;
    color: #94a3b8;
    border: none;
    border-radius: 8px;
    padding: 12px 16px;
    text-align: left;
    font-size: 14px;
    font-weight: 600;
}
QFrame#sidebarFrame QPushButton:hover {
    background-color: #334155;
    color: #e2e8f0;
}
QFrame#sidebarFrame QPushButton:checked,
QFrame#sidebarFrame QPushButton[active="true"] {
    background-color: %1;
    color: #ffffff;
}

QFrame#headerFrame {
    background-color: #1e293b;
    border-bottom: 1px solid #334155;
}

QPushButton {
    background-color: %1;
    color: #ffffff;
    border: none;
    border-radius: 8px;
    padding: 10px 20px;
    font-size: 14px;
    font-weight: 600;
}
QPushButton:hover { background-color: %2; }
QPushButton:pressed { background-color: #1e40af; }

QLineEdit {
    background-color: #1e293b;
    color: #e2e8f0;
    border: 2px solid #334155;
    border-radius: 8px;
    padding: 10px 14px;
    font-size: 14px;
}
QLineEdit:focus { border: 2px solid %1; }

QTableWidget {
    background-color: #1e293b;
    color: #e2e8f0;
    border: 1px solid #334155;
    border-radius: 8px;
    gridline-color: #334155;
}
QTableWidget::item { padding: 8px; border-bottom: 1px solid #334155; }
QTableWidget::item:selected { background-color: %1; color: #ffffff; }
QHeaderView::section {
    background-color: #0f172a;
    color: #94a3b8;
    border: none;
    border-bottom: 2px solid #334155;
    padding: 10px;
    font-weight: 700;
    font-size: 13px;
}

QComboBox {
    background-color: #1e293b;
    color: #e2e8f0;
    border: 2px solid #334155;
    border-radius: 8px;
    padding: 8px 14px;
    font-size: 14px;
}
QComboBox:hover { border: 2px solid %1; }
QComboBox QAbstractItemView {
    background-color: #1e293b;
    color: #e2e8f0;
    border: 1px solid #334155;
    selection-background-color: %1;
    selection-color: #ffffff;
}
QComboBox::drop-down { border: none; width: 30px; }
QComboBox::down-arrow {
    border-left: 5px solid transparent;
    border-right: 5px solid transparent;
    border-top: 6px solid #94a3b8;
    margin-right: 10px;
}

QProgressBar {
    background-color: #334155;
    border: none;
    border-radius: 6px;
    height: 14px;
    text-align: center;
    color: #e2e8f0;
    font-size: 11px;
}
QProgressBar::chunk { background-color: %1; border-radius: 6px; }

QDateEdit {
    background-color: #1e293b;
    color: #e2e8f0;
    border: 2px solid #334155;
    border-radius: 8px;
    padding: 8px;
    font-size: 14px;
}
QDateEdit:focus { border: 2px solid %1; }

QScrollBar:vertical {
    background-color: #1e293b;
    width: 8px;
    border: none;
    border-radius: 4px;
}
QScrollBar::handle:vertical {
    background-color: #475569;
    border-radius: 4px;
    min-height: 30px;
}
QScrollBar::handle:vertical:hover { background-color: %3; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: none; }

QLabel { background-color: transparent; }
QScrollArea { border: none; background: transparent; }
QScrollArea > QWidget > QWidget { background: transparent; }
)").arg(accent, accentHover, accentLight);

        } else {
            return QString(R"(
/* ══ LIGHT GLOBAL ══ */
QWidget {
    background-color: #f0f2f5;
    color: #1a1a2e;
    font-family: 'Segoe UI', Arial, sans-serif;
    font-size: 14px;
}
QMainWindow { background-color: #f0f2f5; }

QFrame#sidebarFrame {
    background-color: #ffffff;
    border-right: 1px solid #e2e8f0;
}
QFrame#sidebarFrame QPushButton {
    background-color: transparent;
    color: #64748b;
    border: none;
    border-radius: 8px;
    padding: 12px 16px;
    text-align: left;
    font-size: 14px;
    font-weight: 600;
}
QFrame#sidebarFrame QPushButton:hover {
    background-color: #f1f5f9;
    color: #1e293b;
}
QFrame#sidebarFrame QPushButton:checked,
QFrame#sidebarFrame QPushButton[active="true"] {
    background-color: %1;
    color: #ffffff;
}

QFrame#headerFrame {
    background-color: #ffffff;
    border-bottom: 1px solid #e2e8f0;
}

QPushButton {
    background-color: %1;
    color: #ffffff;
    border: none;
    border-radius: 8px;
    padding: 10px 20px;
    font-size: 14px;
    font-weight: 600;
}
QPushButton:hover { background-color: %2; }
QPushButton:pressed { background-color: #1e40af; }

QLineEdit {
    background-color: #ffffff;
    color: #1e293b;
    border: 2px solid #e2e8f0;
    border-radius: 8px;
    padding: 10px 14px;
    font-size: 14px;
}
QLineEdit:focus { border: 2px solid %1; }

QTableWidget {
    background-color: #ffffff;
    color: #1e293b;
    border: 1px solid #e2e8f0;
    border-radius: 8px;
    gridline-color: #f1f5f9;
}
QTableWidget::item { padding: 8px; border-bottom: 1px solid #f1f5f9; }
QTableWidget::item:selected { background-color: %1; color: #ffffff; }
QHeaderView::section {
    background-color: #f8fafc;
    color: #64748b;
    border: none;
    border-bottom: 2px solid #e2e8f0;
    padding: 10px;
    font-weight: 700;
    font-size: 13px;
}

QComboBox {
    background-color: #ffffff;
    color: #1e293b;
    border: 2px solid #e2e8f0;
    border-radius: 8px;
    padding: 8px 14px;
    font-size: 14px;
}
QComboBox:hover { border: 2px solid %1; }
QComboBox QAbstractItemView {
    background-color: #ffffff;
    color: #1e293b;
    border: 1px solid #e2e8f0;
    selection-background-color: %1;
    selection-color: #ffffff;
}
QComboBox::drop-down { border: none; width: 30px; }
QComboBox::down-arrow {
    border-left: 5px solid transparent;
    border-right: 5px solid transparent;
    border-top: 6px solid #64748b;
    margin-right: 10px;
}

QProgressBar {
    background-color: #e2e8f0;
    border: none;
    border-radius: 6px;
    height: 14px;
    text-align: center;
    color: #1e293b;
    font-size: 11px;
}
QProgressBar::chunk { background-color: %1; border-radius: 6px; }

QDateEdit {
    background-color: #ffffff;
    color: #1e293b;
    border: 2px solid #e2e8f0;
    border-radius: 8px;
    padding: 8px;
    font-size: 14px;
}
QDateEdit:focus { border: 2px solid %1; }

QScrollBar:vertical {
    background-color: #f1f5f9;
    width: 8px;
    border: none;
    border-radius: 4px;
}
QScrollBar::handle:vertical {
    background-color: #cbd5e1;
    border-radius: 4px;
    min-height: 30px;
}
QScrollBar::handle:vertical:hover { background-color: %3; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: none; }

QLabel { background-color: transparent; }
QScrollArea { border: none; background: transparent; }
QScrollArea > QWidget > QWidget { background: transparent; }
)").arg(accent, accentHover, accentLight);
        }
    }
};

// ─────────────────────────────────────────────
class Setting : public QWidget
{
    Q_OBJECT

public:
    explicit Setting(ApplicationManager *appManager, QWidget *parent = nullptr);
    ~Setting();

signals:
    void themeChanged(const QString &theme);
    void languageChanged(const QString &language);

private:
    Ui::Setting *ui;
    ApplicationManager *app;
    QSettings *appSettings;
};

#endif // SETTING_H
