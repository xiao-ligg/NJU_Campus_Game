cmake_minimum_required(VERSION 3.5)
project(nju_campus LANGUAGES CXX)

# -------------------- 编译类型 --------------------
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

# -------------------- C++ 标准 & Qt --------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_PREFIX_PATH "C:/Qt/6.10.1/mingw_64")  # Qt Kit Dir
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# 编译选项
add_compile_options("$<$<C_COMPILER_ID:MSVC>:/utf-8>")
add_compile_options("$<$<CXX_COMPILER_ID:MSVC>:/utf-8>")
find_package(Qt6 COMPONENTS Widgets Multimedia Network REQUIRED)

# -------------------- 源文件 --------------------
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/src SRC_FILES)
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/map MAP_FILES)
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/entity ENTITY_FILES)
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/story STORY_FILES)
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/src/mainwindow MAINWINDOW_FILES)
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/core CORE_FILES)

# 新增：事件系统源文件
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/events EVENTS_FILES)
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/events/dialogue DIALOGUE_FILES)
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/events/minigame MINIGAME_FILES)
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/events/simple SIMPLE_EVENT_FILES)
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/ui/events UI_EVENTS_FILES)
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/ui/events/dialogue UI_DIALOGUE_FILES)
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/ui/events/minigame UI_MINIGAME_FILES)

set(PROJECT_ROOT "${CMAKE_SOURCE_DIR}")
add_definitions(-DPROJECT_ROOT="${PROJECT_ROOT}")


list(APPEND SRC_FILES ${MAP_FILES} ${ENTITY_FILES} ${RENDER_FILES} ${STORY_FILES} ${MAINWINDOW_FILES} ${CORE_FILES} 
     ${EVENTS_FILES} ${DIALOGUE_FILES} ${MINIGAME_FILES} ${SIMPLE_EVENT_FILES}
     ${UI_EVENTS_FILES} ${UI_DIALOGUE_FILES} ${UI_MINIGAME_FILES})

# -------------------- 可执行文件 --------------------
add_executable(${PROJECT_NAME} ${SRC_FILES}
    CONSTANTS.h)

# -------------------- include --------------------
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/mainwindow
    ${CMAKE_CURRENT_SOURCE_DIR}/map
    ${CMAKE_CURRENT_SOURCE_DIR}/entity
    ${CMAKE_CURRENT_SOURCE_DIR}/story
    ${CMAKE_CURRENT_SOURCE_DIR}/core
    ${CMAKE_CURRENT_SOURCE_DIR}/events
    ${CMAKE_CURRENT_SOURCE_DIR}/events/dialogue
    ${CMAKE_CURRENT_SOURCE_DIR}/events/minigame
    ${CMAKE_CURRENT_SOURCE_DIR}/events/simple
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/events
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/events/dialogue
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/events/minigame
)
# -------------------- 复制 map 资源 --------------------
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_CURRENT_SOURCE_DIR}/map
    $<TARGET_FILE_DIR:${PROJECT_NAME}>/map
)

# -------------------- 复制 data 资源 --------------------
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_CURRENT_SOURCE_DIR}/data
    $<TARGET_FILE_DIR:${PROJECT_NAME}>/data
)


# -------------------- tmxlite（静态链接） --------------------
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/external/tmxlite/CMakeLists.txt")
    # 强制静态库
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build static tmxlite" FORCE)
    add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/external/tmxlite)

    # 告诉 tmxlite 使用静态库宏
    target_compile_definitions(${PROJECT_NAME} PRIVATE TMXLITE_STATIC)

    target_link_libraries(${PROJECT_NAME} PRIVATE tmxlite)
    target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/external/tmxlite/include)
else()
    message(FATAL_ERROR "tmxlite subdirectory not found at external/tmxlite.")
endif()

# -------------------- Qt --------------------
target_link_libraries(${PROJECT_NAME} PRIVATE Qt6::Widgets Qt6::Multimedia Qt6::Network)

# -------------------- 子模块 mainwindow --------------------
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/mainwindow/CMakeLists.txt")
    add_subdirectory(src/mainwindow)
endif()
