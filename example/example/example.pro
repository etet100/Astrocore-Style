QT += widgets svg

CONFIG += c++17

include(../../src/astrocore-style/astrocore-style.pri)

INCLUDEPATH += $$PWD

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    icontheme.cpp \
    panels/projectspanel.cpp \
    panels/documentspanel.cpp \
    panels/editorpanel.cpp \
    panels/datapanel.cpp \
    panels/formpanel.cpp \
    panels/outputpanel.cpp \
    panels/inspectorpanel.cpp \
    panels/statusbarwidget.cpp

HEADERS += \
    mainwindow.h \
    icontheme.h \
    panels/projectspanel.h \
    panels/documentspanel.h \
    panels/editorpanel.h \
    panels/datapanel.h \
    panels/formpanel.h \
    panels/outputpanel.h \
    panels/inspectorpanel.h \
    panels/statusbarwidget.h

FORMS += \
    mainwindow.ui \
    panels/projectspanel.ui \
    panels/documentspanel.ui \
    panels/editorpanel.ui \
    panels/datapanel.ui \
    panels/formpanel.ui \
    panels/outputpanel.ui \
    panels/inspectorpanel.ui \
    panels/statusbarwidget.ui

RESOURCES += \
    icons.qrc

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
