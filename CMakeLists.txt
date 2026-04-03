cmake_minimum_required(VERSION 3.21)

project(ViscoControlCentralCtrl VERSION 0.1 LANGUAGES CXX)

if(MSVC)
    add_compile_options(/MP)
    add_compile_options(/Zi)
    add_link_options(/DEBUG:FASTLINK)
endif()

find_program(CCACHE_PROGRAM ccache)
if(CCACHE_PROGRAM)
    set(CMAKE_CXX_COMPILER_LAUNCHER "${CCACHE_PROGRAM}")
endif()

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets QuickControls2 QuickWidgets VirtualKeyboard SerialPort PrintSupport)
qt_add_resources(MyVirtualKeyboardApp_RESOURCES
    app.qrc
)

set(PROJECT_SOURCES
        main.cpp
        mainwindow.cpp
        mainwindow.h
        mainwindow.ui
        serialworker.cpp
        serialworker.h
        xbee.cpp
        xbee.h
        viscositycontrol.cpp
        viscositycontrol.h
        settingitemdescription.cpp
        settingitemdescription.h
        settingitemdescription.ui
        settingspvalue.cpp
        settingspvalue.h
        settingspvalue.ui
        selectcolordialog.cpp
        selectcolordialog.h
        selectcolordialog.ui
        color_def.h
        color_style.h
        color_util.h
        label_style.h
        label_util.h
        resources.qrc
        libs/qcustomplot/qcustomplot.cpp
        libs/qcustomplot/qcustomplot.h
        libs/ifcpmgr/ifcpmgr.h
        ${MyVirtualKeyboardApp_RESOURCES}
)

# ターゲット作成
qt_add_executable(ViscoControlCentralCtrl
    MANUAL_FINALIZATION
    ${PROJECT_SOURCES}
)

# target_precompiled_headers(ViscoControlCentralCtrl PRIVATE
#     <QtCore/QtCore>
#     <QtGui/QtGui>
#     <QtWidgets/QtWidgets>
# )

target_link_libraries(ViscoControlCentralCtrl PRIVATE
    Qt6::Widgets
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::QuickWidgets
    Qt6::VirtualKeyboard
    Qt6::SerialPort
    Qt6::PrintSupport
)

# NOMINMAX を常時定義し、DEV_ENV は Debug時のみ定義
target_compile_definitions(ViscoControlCentralCtrl PRIVATE
    NOMINMAX
    $<$<CONFIG:Debug>:DEV_ENV>
    # $<$<CONFIG:Release>:DEV_ENV>
    $<$<CONFIG:Release>:QT_NO_DEBUG_OUTPUT>
)

# if(FALSE)
if(NOT CMAKE_BUILD_TYPE STREQUAL "Debug")
# Interface VAC-JH13A ヘッダ・ライブラリ設定
target_include_directories(ViscoControlCentralCtrl PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/libs/ifcpmgr"
)
target_link_libraries(ViscoControlCentralCtrl PRIVATE "C:/Program Files (x86)/Interface/IFCPMGR/lib/x64/IFCPMGR.lib")
endif()

# include(GNUInstallDirs)
# install(TARGETS ViscoControlCentralCtrl
#     BUNDLE DESTINATION .
#     LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
#     RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
# )


qt_finalize_executable(ViscoControlCentralCtrl)
