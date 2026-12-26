QT += widgets
CONFIG += c++17
TEMPLATE = app
TARGET = FoodLoop

SOURCES += \
    main.cpp \
    FoodLoopData.cpp \
    FoodLogic.cpp \
    FileManager.cpp \
    DonorForm.cpp \
    RecipientForm.cpp \
    MainWindow.cpp

HEADERS += \
    FoodLoopData.h \
    FoodLogic.h \
    FileManager.h \
    DonorForm.h \
    RecipientForm.h \
    MainWindow.h
