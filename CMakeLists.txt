cmake_minimum_required(VERSION 3.16)
project(FCAI_BoardGames CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---------------------------------------------------------------
# Sources: everything under src/ (sub-folders allowed, e.g. src/SUS/).
# main.cpp (console entry) and *_Windows.cpp (GUI entry) are excluded
# from the shared list because each has its own entry point.
# ---------------------------------------------------------------
file(GLOB_RECURSE ALL_CPP CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*.cpp)
file(GLOB_RECURSE ALL_H   CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*.h)

set(GAME_SOURCES ${ALL_CPP})
list(FILTER GAME_SOURCES EXCLUDE REGEX ".*/main\\.cpp$")
list(FILTER GAME_SOURCES EXCLUDE REGEX ".*_Windows\\.cpp$")

# Let "#include "X.h"" work from any sub-folder
set(INCLUDE_DIRS ${CMAKE_SOURCE_DIR}/src)
foreach(h ${ALL_H})
    get_filename_component(d ${h} DIRECTORY)
    list(APPEND INCLUDE_DIRS ${d})
endforeach()
list(REMOVE_DUPLICATES INCLUDE_DIRS)

# ---------------- Console app ----------------
add_executable(games_console ${CMAKE_SOURCE_DIR}/src/main.cpp ${GAME_SOURCES})
target_include_directories(games_console PRIVATE ${INCLUDE_DIRS})

# dict.txt next to the executable (Word Tic-Tac-Toe reads it at runtime)
add_custom_command(TARGET games_console POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_SOURCE_DIR}/src/dict.txt $<TARGET_FILE_DIR:games_console>/dict.txt)

# ---------------- GUI app (bonus, Windows only) ----------------
if(WIN32)
    file(GLOB GUI_ENTRY CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*_Windows.cpp)
    if(GUI_ENTRY)
        add_executable(games_gui WIN32 ${GUI_ENTRY} ${GAME_SOURCES})
        target_include_directories(games_gui PRIVATE ${INCLUDE_DIRS})
        add_custom_command(TARGET games_gui POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    ${CMAKE_SOURCE_DIR}/src/dict.txt $<TARGET_FILE_DIR:games_gui>/dict.txt)
    endif()
endif()
