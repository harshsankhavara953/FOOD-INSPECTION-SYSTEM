QT       += core gui widgets charts sql printsupport

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

DEFINES += QT_DEPRECATED_WARNINGS

SOURCES += \
    applicationmanager.cpp \
    dashboard.cpp \
    databasemanager.cpp \
    databaseworker.cpp \
    hardware.cpp \
    home.cpp \
    languagemanager.cpp \
    log.cpp \
    login.cpp \
    main.cpp \
    mainwindow.cpp \
    report.cpp \
    setting.cpp

HEADERS += \
    applicationmanager.h \
    dashboard.h \
    databasemanager.h \
    databaseworker.h \
    hardware.h \
    home.h \
    languagemanager.h \
    log.h \
    login.h \
    mainwindow.h \
    report.h \
    setting.h

FORMS += \
    login.ui \
    dashboard.ui \
    home.ui \
    log.ui \
    hardware.ui \
    report.ui \
    setting.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

RESOURCES += \
    img.qrc

# Copy translations folder to build output
win32 {
    TRANS_SRC = $$shell_path($$PWD/translations)
    TRANS_DST = $$shell_path($$OUT_DIR/translations)
    QMAKE_POST_LINK += xcopy /Y /I /E \"$$TRANS_SRC\" \"$$TRANS_DST\"
}
