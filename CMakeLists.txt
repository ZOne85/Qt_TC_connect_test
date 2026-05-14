cmake_minimum_required(VERSION 3.16)
project(Heatmaplinksave_test LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets Gui)

# 让编译器找到头文件目录
include_directories(${CMAKE_SOURCE_DIR}/inc)

# 源文件、头文件、UI 文件都按新路径写
qt_add_executable(Heatmaplinksave_test
    main.cpp
    src/mainwindow.cpp
    inc/mainwindow.h
    mainwindow.ui
    inc/SgpDataModel.h
    src/SgpDataModel.cpp
    inc/SgpApi.h
    inc/SgpParam.h
)

target_link_libraries(Heatmaplinksave_test PRIVATE
    Qt6::Core
    Qt6::Widgets
    Qt6::Gui
)

target_link_directories(Heatmaplinksave_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(Heatmaplinksave_test PRIVATE SgpApi.lib)

add_custom_command(
    TARGET Heatmaplinksave_test POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/SgpApi.dll
        $<TARGET_FILE_DIR:Heatmaplinksave_test>/SgpApi.dll
)