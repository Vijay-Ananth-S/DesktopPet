# GoogleTest: use an installed copy if present, otherwise download it.
find_package(GTest QUIET)
if(NOT GTest_FOUND)
    FetchContent_Declare(googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)  # match MSVC's /MD runtime
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
endif()
include(GoogleTest)

# Pure logic tests: no Qt, no window, run in milliseconds.
add_executable(desktoppet_tests
    CharacterManagerTest.cpp
    TapCounterTest.cpp
    TaskTest.cpp
    TodoManagerTest.cpp
    LineTaskSyncTest.cpp
    DatabaseManagerTest.cpp
    ReminderTest.cpp
    IdleTrackerTest.cpp
)
target_link_libraries(desktoppet_tests PRIVATE desktoppet_core GTest::gtest_main)
gtest_discover_tests(desktoppet_tests DISCOVERY_MODE PRE_TEST)

# Qt-based tests: assets load correctly, settings round-trip, notepad sync.
add_executable(desktoppet_qt_tests
    AssetsTest.cpp
    SettingsManagerTest.cpp
    NotepadControllerTest.cpp
)
target_link_libraries(desktoppet_qt_tests PRIVATE desktoppet_qt GTest::gtest)
target_compile_definitions(desktoppet_qt_tests PRIVATE
    DESKTOPPET_TEST_ASSETS="${PROJECT_SOURCE_DIR}/assets")
gtest_discover_tests(desktoppet_qt_tests DISCOVERY_MODE PRE_TEST
    PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
