QT += qml quick

CONFIG += c++17 qmltypes
DEFINES += EXEC6502
#DEFINES += EMU65_DEBUG

QML_IMPORT_NAME = EMU65
QML_IMPORT_MAJOR_VERSION = 1

# Additional import path used to resolve QML modules in Creator's code model
QML_IMPORT_PATH =

DESTDIR = $$PWD

# If your application uses the Qt Mobility libraries, uncomment the following
# lines and add the respective components to the MOBILITY variable.
# CONFIG += mobility
# MOBILITY +=

# The .cpp file which was generated for your project. Feel free to hack it.
SOURCES += src/main.cpp \
    src/debug/aiminspector.cpp \
    src/aim65.cpp \
    src/iocomponents/channel.cpp \
    src/iocomponents/cpuchannel.cpp \
    src/iocomponents/iobus.cpp \
    src/iocomponents/iochannel.cpp \
    src/iocomponents/iocomponent.cpp \
    src/iocomponents/iocomponentirq.cpp \
    src/iocomponents/leddisplay.cpp \
    src/iocomponents/keyboard.cpp \
    src/iocomponents/printer.cpp \
    src/iocomponents/audiotape.cpp \
    src/M6502/cpu.cpp \
    src/M6502/M6502.cpp \
    src/ui/uiproxy.cpp \
    src/ui/uiproxycollection.cpp \
    src/ui/keyboardqtproxy.cpp \
    src/ui/leddisplayqtproxy.cpp \
    src/ui/aim65proxy.cpp \
    src/ui/aim65controller.cpp \
    src/filehandling/imageloader.cpp \
    src/filehandling/fileprinter.cpp

# Installation path
# target.path =


HEADERS += include/aim65.h \
    include/globals.h \
    include/debug/aiminspector.h \
    include/iocomponents/channel.h \
    include/iocomponents/cpuchannel.h \
    include/iocomponents/iobus.h \
    include/iocomponents/iochannel.h \
    include/iocomponents/iocomponent.h \
    include/iocomponents/iocomponentirq.h \
    include/iocomponents/leddisplay.h \
    include/iocomponents/keyboard.h \
    include/iocomponents/printer.h \
    include/iocomponents/audiotape.h \
    include/M6502/cpu.h \
    include/M6502/M6502.h \
    include/ui/uiproxy.h \
    include/ui/uiproxycollection.h \
    include/ui/leddisplayqtproxy.h \
    include/ui/aim65proxy.h \
    include/ui/aim65controller.h \
    include/ui/keyboardqtproxy.h \
    include/filehandling/imageloader.h \
    include/filehandling/fileprinter.h \

INCLUDEPATH += include/ui include/debug

TARGET = EMU65

RESOURCES += qml/emu65-qml.qrc

OTHER_FILES += \
    qml/EMU65/Main.qml \
    qml/EMU65/DebugWindow.qml
