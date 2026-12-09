cmake_minimum_required(VERSION 3.21)   # oldest CMake version this file supports
project(Lantern LANGUAGES CXX) # project name. CXX means C++

set(CMAKE_CXX_STANDARD 23)             # use C++23
set(CMAKE_CXX_STANDARD_REQUIRED ON)    # fail instead of silently using an older version
set(CMAKE_AUTOMOC ON)                  # run Qt's moc automatically (needed for signals and slots)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)  # write build/compile_commands.json so clangd can find Qt headers
set(CMAKE_CXX_EXTENSIONS OFF)          # use standard C++, not the GNU dialect

find_package(Qt6 REQUIRED COMPONENTS Widgets Network Sql)   # find the Qt that Homebrew installed

# The engine: plain C++, no Qt. Built as a library so the other two targets can use it
add_library(engine
    engine/engine.cpp                  # add each new engine .cpp file to this list
    engine/ops.cpp
    engine/tokenizer.cpp
    engine/transformer.cpp
)
target_include_directories(engine PUBLIC engine)   # lets other targets #include engine headers

# Command-line program for testing the engine without the UI
add_executable(engine_cli cli/main.cpp)
target_link_libraries(engine_cli PRIVATE engine)

# The Qt app
add_executable(app 
    app/main.cpp
    app/main-window.cpp
    app/enter-submit-plain-text-edit.cpp
    app/database.cpp
    app/message.cpp
    app/sidebar.cpp
    app/hardware.cpp
    app/presets.cpp
    app/questionnaire-dialog.cpp
)
qt_add_resources(app "styles"
    PREFIX "/"
    BASE "app"
    FILES app/style.qss
)
target_link_libraries(app PRIVATE engine Qt6::Widgets Qt6::Network Qt6::Sql)
