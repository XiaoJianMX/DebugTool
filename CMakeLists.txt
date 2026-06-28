cmake_minimum_required(VERSION 3.16)

project(DebugAssistant VERSION 1.0 LANGUAGES CXX)

set(CMAKE_AUTOUIC OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS
    Widgets
    Gui
    Network
    SerialPort
    SerialBus
    Mqtt
)

set(PROJECT_SOURCES
    main.cpp
    mainwindow.cpp
    mainwindow.h

    core/icommunication.h
    core/communicationmanager.h
    core/communicationmanager.cpp
    core/dataformatter.h
    core/dataformatter.cpp
    core/loghandler.h
    core/loghandler.cpp

    protocols/tcpserverworker.h
    protocols/tcpserverworker.cpp
    protocols/tcpclientworker.h
    protocols/tcpclientworker.cpp
    protocols/serialworker.h
    protocols/serialworker.cpp

    utils/timehelper.h
    utils/timehelper.cpp
    utils/hexhelper.h
    utils/hexhelper.cpp
    utils/crchelper.h
    utils/crchelper.cpp
    utils/configmanager.h
    utils/configmanager.cpp
    utils/shortcutmanager.h
    utils/shortcutmanager.cpp

    widgets/logdisplay.h
    widgets/logdisplay.cpp

    widgets/theme/themedefines.h
    widgets/theme/themedefines.cpp
    widgets/theme/thememanager.h
    widgets/theme/thememanager.cpp
    widgets/theme/themestyles.h
    widgets/theme/themestyles.cpp
    widgets/theme/responsiveutils.h
    widgets/theme/responsiveutils.cpp

    widgets/components/uifactory.h
    widgets/components/uifactory.cpp
    widgets/components/statuspill.h
    widgets/components/statuspill.cpp
    widgets/components/formrow.h
    widgets/components/formrow.cpp

    widgets/configpanels/tcpconfigpanel.h
    widgets/configpanels/tcpconfigpanel.cpp
    widgets/configpanels/serialconfigpanel.h
    widgets/configpanels/serialconfigpanel.cpp
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(DebugAssistant
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
    )
else()
    if(ANDROID)
        add_library(DebugAssistant SHARED ${PROJECT_SOURCES})
    else()
        add_executable(DebugAssistant ${PROJECT_SOURCES})
    endif()
endif()

target_include_directories(DebugAssistant PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(DebugAssistant PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Gui
    Qt${QT_VERSION_MAJOR}::Network
    Qt${QT_VERSION_MAJOR}::SerialPort
    Qt${QT_VERSION_MAJOR}::SerialBus
    Qt${QT_VERSION_MAJOR}::Mqtt
)

if(${QT_VERSION} VERSION_LESS 6.1.0)
    set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.DebugAssistant)
endif()
set_target_properties(DebugAssistant PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS DebugAssistant
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(DebugAssistant)
endif()
