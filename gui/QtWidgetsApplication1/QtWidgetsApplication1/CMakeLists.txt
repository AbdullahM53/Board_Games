cmake_minimum_required(VERSION 3.16)
project(BoardGames LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()
find_package(Qt6 REQUIRED COMPONENTS Widgets)

file(GLOB SRC CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/*.cpp")
# شيل الـ main القديمة والنسخة المكررة
list(FILTER SRC EXCLUDE REGEX "/(main_gui|XO4x4_Game_1)\\.cpp$")

add_executable(BoardGames ${SRC})
target_link_libraries(BoardGames PRIVATE Qt6::Widgets)

if(MSVC)
    target_compile_options(BoardGames PRIVATE /utf-8)
endif()

if(EXISTS "${CMAKE_SOURCE_DIR}/dict.txt")
    add_custom_command(TARGET BoardGames POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/dict.txt" $<TARGET_FILE_DIR:BoardGames>)
endif()
