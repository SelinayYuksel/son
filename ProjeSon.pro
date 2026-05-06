QT += core gui widgets opengl openglwidgets

LIBS += -lassimp
INCLUDEPATH += $$PWD/imu_lib

LIBS += -L$$PWD/imu_lib
LIBS += -lmti7driver

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    myglwidget.cpp \
    rgbselectionwidget.cpp

HEADERS += \
    mainwindow.h \
    myglwidget.h \
    rgbselectionwidget.h

FORMS += \
    mainwindow.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

DISTFILES += \
    ../Downloads/models1/models/Candela Anthracite Marble_BaseColor.jpg \
    ../Downloads/models1/models/Candela Anthracite Marble_Normal.jpg \
    ../Downloads/models1/models/Candela Anthracite Marble_Roughness.png \
    ../Downloads/models1/models/untitled.bin \
    ../Downloads/models1/models/untitled.gltf \

