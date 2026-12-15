cmake_minimum_required(VERSION 3.16)
project(FCAI_BoardGames CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---------------------------------------------------------------
# Sources: everything under src/ (sub-folders allowed, e.g. src/SUS/).
# main.cpp, *_Windows.cpp, and src/GUI/* are excluded from GAME_SOURCES.
# ---------------------------------------------------------------
file(GLOB_RECURSE ALL_CPP CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*.cpp)
file(GLOB_RECURSE ALL_H   CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*.h)

set(GAME_SOURCES ${ALL_CPP})
list(FILTER GAME_SOURCES EXCLUDE REGEX ".*/main\\.cpp$")
list(FILTER GAME_SOURCES EXCLUDE REGEX ".*_Windows\\.cpp$")
list(FILTER GAME_SOURCES EXCLUDE REGEX ".*/GUI/.*\\.cpp$")

# Let "#include "X.h"" work from any sub-folder
set(INCLUDE_DIRS ${CMAKE_SOURCE_DIR}/src${CMAKE_SOURCE_DIR}/src/GUI/include)
foreach(h ${ALL_H})
    get_filename_component(d ${h} DIRECTORY)
    list(APPEND INCLUDE_DIRS ${d})
endforeach()
list(REMOVE_DUPLICATES INCLUDE_DIRS)

# ---------------- Console app ----------------
add_executable(games_console ${CMAKE_SOURCE_DIR}/src/main.cpp ${GAME_SOURCES})
target_include_directories(games_console PRIVATE ${INCLUDE_DIRS})

add_custom_command(TARGET games_console POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_SOURCE_DIR}/src/dict.txt $<TARGET_FILE_DIR:games_console>/dict.txt)

# ---------------- Old Win32 GUI app (kept intact) ----------------
if(WIN32)
    file(GLOB GUI_ENTRY CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*_Windows.cpp)
    if(GUI_ENTRY)
        add_executable(games_gui WIN32 ${GUI_ENTRY}${GAME_SOURCES})
        target_include_directories(games_gui PRIVATE ${INCLUDE_DIRS})
        add_custom_command(TARGET games_gui POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    ${CMAKE_SOURCE_DIR}/src/dict.txt $<TARGET_FILE_DIR:games_gui>/dict.txt)
    endif()
endif()

# ---------------- BoardGameSuite: Modern WebView2 + Voice + Online ----------------
if(WIN32)
    set(SUITE_SOURCES
        ${CMAKE_SOURCE_DIR}/src/GUI/gui_main.cpp
        ${CMAKE_SOURCE_DIR}/src/GUI/GuiBridge.cpp
        ${GAME_SOURCES}
    )

    add_executable(BoardGameSuite WIN32 ${SUITE_SOURCES})
    target_include_directories(BoardGameSuite PRIVATE ${INCLUDE_DIRS})

    target_link_libraries(BoardGameSuite PRIVATE
        ole32
        comctl32
        oleaut32
        uuid
        gdi32
        shlwapi
        version
        advapi32
    )

    # Static link MinGW runtime so the .exe runs standalone on any PC
    if(MINGW)
        target_link_options(BoardGameSuite PRIVATE -static -static-libgcc -static-libstdc++)
    endif()

    # Copy dict.txt and web/ assets next to BoardGameSuite.exe
    add_custom_command(TARGET BoardGameSuite POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${CMAKE_SOURCE_DIR}/src/dict.txt $<TARGET_FILE_DIR:BoardGameSuite>/dict.txt
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_SOURCE_DIR}/src/GUI/web$<TARGET_FILE_DIR:BoardGameSuite>/web)
endif()