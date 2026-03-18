#include <QApplication>
#include <QSplashScreen>
#include <QPixmap>
#include <QTimer>
#include <QScreen>
#include "applicationmanager.h"
#include "setting.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // Restore the last saved theme before any window opens
    ThemeManager::instance()->loadSavedTheme();

    // ── Splash Screen (2 seconds, full-screen) ──
    QScreen *screen = QGuiApplication::primaryScreen();
    QRect screenGeometry = screen->geometry();

    QPixmap splashPix(":/images/ishitva.png");
    splashPix = splashPix.scaled(screenGeometry.size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);

    QSplashScreen splash(splashPix, Qt::WindowStaysOnTopHint | Qt::FramelessWindowHint);
    splash.setGeometry(screenGeometry);
    splash.showFullScreen();
    a.processEvents();

    // Start main app after 2 seconds
    ApplicationManager manager;

    QTimer::singleShot(2000, [&splash, &manager]() {
        splash.close();
        manager.start();
    });

    return a.exec();
}
