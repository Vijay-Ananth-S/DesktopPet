# =============================================================================
# Desktop Pet - top-level build script
#
#   desktoppet_core  : Qt-free logic (rotation, taps, tasks, sync, SQLite)
#   desktoppet_qt    : Qt-based modules (windows, settings, logging)
#   desktoppet       : the Windows executable (no console window)
#   desktoppet_tests : GoogleTest unit tests
#
# The version below is the ONLY place the version number is written. The
# Python wheel reads it from here (see pyproject.toml).
# =============================================================================
cmake_minimum_required(VERSION 3.21)
project(DesktopPet VERSION 1.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)  # lets VS Code IntelliSense find headers

option(DESKTOPPET_BUILD_TESTS "Build the GoogleTest unit tests" ON)

if(MSVC)
    add_compile_options(/W4 /permissive- /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# --- Qt 6 --------------------------------------------------------------------
# Set CMAKE_PREFIX_PATH to your Qt kit, e.g. C:/Qt/6.8.3/msvc2022_64
find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Widgets Svg)
qt_standard_project_setup()   # enables AUTOMOC (Qt's signal/slot code generator)

# --- SQLite ------------------------------------------------------------------
# Use a system SQLite when one exists (Linux), otherwise download the official
# single-file "amalgamation" once at configure time and compile it in.
include(FetchContent)
find_package(SQLite3 QUIET)
if(NOT SQLite3_FOUND)
    message(STATUS "Using bundled SQLite amalgamation")
    FetchContent_Declare(sqlite_amalgamation
        URL https://www.sqlite.org/2026/sqlite-amalgamation-3540100.zip
            https://www.sqlite.org/2025/sqlite-amalgamation-3540100.zip
        URL_HASH SHA3_256=92281c86e2957f9b9305890f9ac04204caa7b677cc868dc326d942689df28e30
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    FetchContent_MakeAvailable(sqlite_amalgamation)
    add_library(sqlite3_bundled STATIC ${sqlite_amalgamation_SOURCE_DIR}/sqlite3.c)
    target_include_directories(sqlite3_bundled PUBLIC ${sqlite_amalgamation_SOURCE_DIR})
    target_compile_definitions(sqlite3_bundled PRIVATE SQLITE_THREADSAFE=1 SQLITE_DEFAULT_FOREIGN_KEYS=1 SQLITE_OMIT_LOAD_EXTENSION)
    set_target_properties(sqlite3_bundled PROPERTIES POSITION_INDEPENDENT_CODE ON)
    if(MSVC)
        target_compile_options(sqlite3_bundled PRIVATE /W0)
    else()
        target_compile_options(sqlite3_bundled PRIVATE -w)
    endif()
    add_library(SQLite::SQLite3 ALIAS sqlite3_bundled)
endif()

# --- Core library: pure C++17, no Qt -----------------------------------------
add_library(desktoppet_core STATIC
    src/common/PetState.h
    src/pet/CharacterManager.cpp
    src/pet/TapCounter.h
    src/pet/IdleTracker.h
    src/reminders/Reminder.cpp
    src/todo/Task.cpp
    src/todo/ITaskStore.h
    src/todo/TodoManager.cpp
    src/notepad/LineTaskSync.cpp
    src/storage/DatabaseManager.cpp
)
target_include_directories(desktoppet_core PUBLIC src)
target_link_libraries(desktoppet_core PUBLIC SQLite::SQLite3)
# The core must stay GUI-free: AUTOMOC is pointless here.
set_target_properties(desktoppet_core PROPERTIES AUTOMOC OFF)

# --- Qt modules (windows, settings, logging) ---------------------------------
add_library(desktoppet_qt STATIC
    src/common/AppConfig.h
    src/common/AppPaths.cpp
    src/common/Logger.cpp
    src/storage/SettingsManager.cpp
    src/pet/CharacterLibrary.cpp
    src/pet/PetAnimator.cpp
    src/pet/PetWindow.cpp
    src/pet/PetController.cpp
    src/pet/PetBehaviour.cpp
    src/pet/SpeechBubble.cpp
    src/reminders/ReminderService.cpp
    src/ui/Theme.cpp
    src/ui/FloatingCard.cpp
    src/notepad/NotepadController.cpp
    src/notepad/NotepadWindow.cpp
    src/todo/TodoWindow.cpp
)
# Small UI icons (tick, close, pin) compiled into the program.
qt_add_resources(desktoppet_qt "ui_icons"
    PREFIX "/ui"
    BASE resources/ui
    FILES resources/ui/check.svg resources/ui/close.svg resources/ui/pin.svg resources/ui/clock.svg)
target_link_libraries(desktoppet_qt PUBLIC desktoppet_core Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Svg)
target_compile_definitions(desktoppet_qt PUBLIC
    DESKTOPPET_SOURCE_ASSETS="${CMAKE_CURRENT_SOURCE_DIR}/assets")

# --- The application ---------------------------------------------------------
# Fill the version into the Windows resource file (shown in Explorer > Properties).
configure_file(resources/desktoppet.rc.in ${CMAKE_CURRENT_BINARY_DIR}/desktoppet.rc @ONLY)
qt_add_executable(desktoppet
    src/main/main.cpp
    src/main/Application.cpp
)
if(WIN32)
    target_sources(desktoppet PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/desktoppet.rc)
endif()
target_link_libraries(desktoppet PRIVATE desktoppet_qt)
target_compile_definitions(desktoppet PRIVATE DESKTOPPET_VERSION="${PROJECT_VERSION}")
set_target_properties(desktoppet PROPERTIES
    WIN32_EXECUTABLE ON          # no black console window on Windows
    MACOSX_BUNDLE OFF)

# Copy assets next to the built exe so it runs straight from the build folder.
add_custom_command(TARGET desktoppet POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/assets $<TARGET_FILE_DIR:desktoppet>/assets
    COMMENT "Copying character assets")

# --- Install / packaging -----------------------------------------------------
# Layout (both for the portable zip and inside the wheel):
#   <bin>/desktoppet.exe, <bin>/Qt6*.dll, <bin>/platforms/..., <bin>/assets/...
if(SKBUILD)
    # Building a Python wheel: put everything inside the Python package.
    set(DESKTOPPET_BIN_DIR desktoppet/bin)
else()
    set(DESKTOPPET_BIN_DIR bin)
endif()

install(TARGETS desktoppet RUNTIME DESTINATION ${DESKTOPPET_BIN_DIR})
install(DIRECTORY assets/ DESTINATION ${DESKTOPPET_BIN_DIR}/assets)

if(WIN32)
    # At install time, run Qt's "windeployqt" tool. It copies the Qt DLLs and
    # plugins (platforms/qwindows.dll, imageformats/qsvg.dll, styles, ...) that
    # desktoppet.exe needs next to it, so colleagues need no Qt installation.
    install(CODE "
        execute_process(
            COMMAND \"$<TARGET_FILE:Qt6::windeployqt>\"
                    $<IF:$<CONFIG:Debug>,--debug,--release>
                    --no-translations --no-system-d3d-compiler --no-opengl-sw
                    \"\${CMAKE_INSTALL_PREFIX}/${DESKTOPPET_BIN_DIR}/desktoppet.exe\"
            RESULT_VARIABLE deploy_result)
        if(NOT deploy_result EQUAL 0)
            message(FATAL_ERROR \"windeployqt failed: \${deploy_result}\")
        endif()
    ")

    # The Microsoft C++ runtime DLLs, copied app-locally, so colleagues don't
    # need to install the "Visual C++ Redistributable".
    if(MSVC)
        set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION ${DESKTOPPET_BIN_DIR})
        include(InstallRequiredSystemLibraries)
    elseif(MINGW)
        # MinGW builds need the GCC runtime DLLs next to the exe instead.
        get_filename_component(_mingw_bin "${CMAKE_CXX_COMPILER}" DIRECTORY)
        foreach(_dll libgcc_s_seh-1.dll libstdc++-6.dll libwinpthread-1.dll)
            if(EXISTS "${_mingw_bin}/${_dll}")
                install(FILES "${_mingw_bin}/${_dll}" DESTINATION ${DESKTOPPET_BIN_DIR})
            endif()
        endforeach()
    endif()
endif()

# --- Tests -------------------------------------------------------------------
if(DESKTOPPET_BUILD_TESTS AND NOT SKBUILD)
    enable_testing()
    add_subdirectory(tests)
endif()
