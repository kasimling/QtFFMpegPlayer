cmake_minimum_required(VERSION 3.16)
project(QtFFmpegPlayer VERSION 1.0 LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)
find_package(PkgConfig REQUIRED)

pkg_check_modules(AVCODEC REQUIRED libavcodec)
pkg_check_modules(AVFORMAT REQUIRED libavformat)
pkg_check_modules(AVUTIL REQUIRED libavutil)
pkg_check_modules(SWSCALE REQUIRED libswscale)

set(PROJECT_SOURCES
    main.cpp
    mainwindow.cpp
    mainwindow.h
)

add_executable(QtFFmpegPlayer ${PROJECT_SOURCES})

target_include_directories(QtFFmpegPlayer PRIVATE
    ${AVCODEC_INCLUDE_DIRS}
    ${AVFORMAT_INCLUDE_DIRS}
    ${AVUTIL_INCLUDE_DIRS}
    ${SWSCALE_INCLUDE_DIRS}
)

target_link_directories(QtFFmpegPlayer PRIVATE
    ${AVCODEC_LIBRARY_DIRS}
    ${AVFORMAT_LIBRARY_DIRS}
    ${AVUTIL_LIBRARY_DIRS}
    ${SWSCALE_LIBRARY_DIRS}
)

target_link_libraries(QtFFmpegPlayer PRIVATE
    Qt6::Widgets
    ${AVCODEC_LIBRARIES}
    ${AVFORMAT_LIBRARIES}
    ${AVUTIL_LIBRARIES}
    ${SWSCALE_LIBRARIES}
)

# 配置安装目标
include(GNUInstallDirs)

# 安装程序到 bin 目录
install(TARGETS QtFFmpegPlayer
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    COMPONENT applications
)

# 对于 Linux 系统，创建快捷方式
if(UNIX AND NOT APPLE)
    # 安装桌面文件
    set(DESKTOP_FILE "${CMAKE_CURRENT_BINARY_DIR}/QtFFmpegPlayer.desktop")
    configure_file(QtFFmpegPlayer.desktop.in ${DESKTOP_FILE} @ONLY)
    install(FILES ${DESKTOP_FILE}
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
        COMPONENT applications
    )

    # 安装图标
    install(FILES QtFFmpegPlayer.png
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/64x64/apps
        COMPONENT applications
    )
endif()
