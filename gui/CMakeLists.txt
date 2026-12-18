cmake_minimum_required(VERSION 3.24)
project(tmper-gui VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Qml Quick QuickControls2 Network Svg Test)
find_package(KF6Kirigami REQUIRED)

qt_standard_project_setup(REQUIRES 6.5)

add_library(tmper_gui_core STATIC
    src/config_store.h
    src/config_store.cpp
    src/ipc_client.h
    src/ipc_client.cpp
    src/lyrics_parser.h
    src/lyrics_parser.cpp
    src/player_controller.h
    src/player_controller.cpp
    src/spectrum_item.h
    src/spectrum_item.cpp
    src/theme_manager.h
    src/theme_manager.cpp
)

target_include_directories(tmper_gui_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(tmper_gui_core PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Network
    Qt6::Svg
)
target_compile_definitions(tmper_gui_core PRIVATE TMPER_VERSION="${PROJECT_VERSION}")

qt_add_executable(tmper-gui
    src/main.cpp
)

qt_add_qml_module(tmper-gui
    URI TmperGui
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/AmbientBackdrop.qml
        qml/TransportBar.qml
        qml/NowPlayingView.qml
        qml/LyricsView.qml
        qml/QueueView.qml
        qml/LibraryView.qml
        qml/PlaylistsView.qml
        qml/SettingsView.qml
    RESOURCES
        resources/io.github.rhyszhang1.tmper.svg
)

target_link_libraries(tmper-gui PRIVATE
    tmper_gui_core
    KF6::Kirigami
)

enable_testing()

qt_add_executable(tmper_gui_tests
    tests/gui_core_tests.cpp
)

target_link_libraries(tmper_gui_tests PRIVATE
    tmper_gui_core
    Qt6::Test
)

add_test(NAME tmper_gui_tests COMMAND tmper_gui_tests)
set_tests_properties(tmper_gui_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
