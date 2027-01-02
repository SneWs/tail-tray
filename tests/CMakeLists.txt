cmake_minimum_required(VERSION 3.21)

project(tail-tray-tests VERSION 0.2.23 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 REQUIRED COMPONENTS Widgets Network Qml QuickWidgets LinguistTools Test)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Network Qml QuickWidgets LinguistTools Test)

set(PROJECT_SOURCES
    ../src/models/TailAccountInfo.h
    ../src/models/TailDeviceInfo.h
    ../src/models/TailUser.h
    ../src/models/TailNetInfo.h
    ../src/models/TailDriveInfo.h
    ../src/models/TailStatus.h
    ../src/models/TailState.h
    ../src/models/TailDnsStatus.h
    ../src/models/CurrentTailPrefs.h
    ../src/models/JsonHelpers.h
    ../src/models/Models.h
    ../src/models/IpnEvents.h 
    ../src/models/TailPrefsConfig.h 
)

macro(BasicTest TestName)
    string(TOLOWER ${TestName} TestSourceFileName)

    set(targetName "test-${TestName}")
    set(testProjectName "${TestName}")

    add_executable(${targetName} 
        ${PROJECT_SOURCES}
        "src/test-${TestSourceFileName}.cpp"
    )

    target_include_directories(${targetName} PRIVATE 
        ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR}
    )


    add_custom_command(TARGET ${targetName} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/data/"
            "$<TARGET_FILE_DIR:${targetName}>/data/"
    )

    target_link_libraries(${targetName} PRIVATE 
        Qt${QT_VERSION_MAJOR}::Widgets 
        Qt${QT_VERSION_MAJOR}::Network 
        Qt${QT_VERSION_MAJOR}::Test
    )

    set_target_properties(${targetName} PROPERTIES
        AUTOMOC ON
        AUTOUIC ON
        AUTORCC ON
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
    )

    add_test(NAME ${testProjectName} WORKING_DIRECTORY "$<TARGET_FILE_DIR:${targetName}>" COMMAND $<TARGET_FILE:${targetName}>)
endmacro()

BasicTest(device-info)

BasicTest(tail-status)

if (TARGET tail-tray)
    set(TRAY_TEST_SOURCES
        ${PROJECT_SOURCES}
        ../resources.qrc
        ../src/MainWindow.cpp
        ../src/MainWindow.h
        ../src/qml/QmlAccountAdapter.cpp
        ../src/qml/QmlAccountAdapter.h
        ../src/qml/QmlAppAdapter.cpp
        ../src/qml/QmlAppAdapter.h
        ../src/qml/QmlDeviceAdapter.cpp
        ../src/qml/QmlDeviceAdapter.h
        ../src/qml/QmlNetworkStatusAdapter.cpp
        ../src/qml/QmlNetworkStatusAdapter.h
        ../src/qml/QmlSettingsAdapter.cpp
        ../src/qml/QmlSettingsAdapter.h
        ../src/qml/QmlTabController.cpp
        ../src/qml/QmlTabController.h
        ../src/qml/QmlTailDriveAdapter.cpp
        ../src/qml/QmlTailDriveAdapter.h
        ../src/qml/QmlThemeAdapter.cpp
        ../src/qml/QmlThemeAdapter.h
        ../src/qml/qml.qrc
        ../src/TrayMenuManager.cpp
        ../src/TrayMenuManager.h
        ../src/TailSettings.cpp
        ../src/TailSettings.h
        ../src/SysCommand.cpp
        ../src/SysCommand.h
        ../src/KnownValues.h
        ../src/TailFileReceiver.cpp
        ../src/TailFileReceiver.h
        ../src/TailRunner.cpp
        ../src/TailRunner.h
        ../src/ManageDriveWindow.cpp
        ../src/ManageDriveWindow.h
        ../src/ManageDriveWindow.ui
        ../src/NetworkStateMonitor.cpp
        ../src/NetworkStateMonitor.h
        ../src/AdvertiseRoutesDlg.cpp
        ../src/AdvertiseRoutesDlg.h
        ../src/AdvertiseRoutesDlg.ui
        ../src/DnsSettingsDlg.cpp
        ../src/DnsSettingsDlg.h
        ../src/DnsSettingsDlg.ui
        ../src/IpnWatcher.cpp
        ../src/IpnWatcher.h
        ../src/PleaseWaitDlg.cpp
        ../src/PleaseWaitDlg.h
        ../src/PleaseWaitDlg.ui
        ../src/NotificationsManager.cpp
        ../src/NotificationsManager.h
        ../src/ScriptManager.cpp
        ../src/ScriptManager.h
        ../src/ThemeManager.cpp
        ../src/ThemeManager.h
        ../src/Version.h
        src/test-tray-menu-manager.cpp
    )

    add_executable(test-tray-menu-manager ${TRAY_TEST_SOURCES})

    target_include_directories(test-tray-menu-manager PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_BINARY_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/../src
    )

    add_custom_command(TARGET test-tray-menu-manager POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/data/"
            "$<TARGET_FILE_DIR:test-tray-menu-manager>/data/"
    )

    target_link_libraries(test-tray-menu-manager PRIVATE
        Qt${QT_VERSION_MAJOR}::Widgets
        Qt${QT_VERSION_MAJOR}::Network
        Qt${QT_VERSION_MAJOR}::Gui
        Qt${QT_VERSION_MAJOR}::Qml
        Qt${QT_VERSION_MAJOR}::QuickWidgets
        Qt${QT_VERSION_MAJOR}::Test
    )

    if (UNIX AND NOT APPLE AND KNOTIFICATIONS_ENABLED)
        target_link_libraries(test-tray-menu-manager PRIVATE KF6::Notifications)
    endif ()

    set_target_properties(test-tray-menu-manager PROPERTIES
        AUTOMOC ON
        AUTOUIC ON
        AUTORCC ON
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
    )

    add_test(NAME tray-menu-manager WORKING_DIRECTORY "$<TARGET_FILE_DIR:test-tray-menu-manager>" COMMAND $<TARGET_FILE:test-tray-menu-manager>)
endif ()
