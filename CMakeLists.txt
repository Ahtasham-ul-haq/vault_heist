cmake_minimum_required(VERSION 3.24)
project(VaultHeistEscapeNetwork VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SFML 3.0 COMPONENTS Graphics Window Audio System Main REQUIRED)

add_library(vault_core
    src/Graph.cpp
    src/GraphAlgorithms.cpp
    src/Validator.cpp
    src/LevelManager.cpp
    src/SaveManager.cpp
    src/ScoreManager.cpp
    src/MissionController.cpp
)
target_include_directories(vault_core PUBLIC include)
target_compile_features(vault_core PUBLIC cxx_std_17)

add_executable(vault_heist WIN32
    src/main.cpp
    src/Game.cpp
    src/AudioManager.cpp
    src/Renderer.cpp
    src/StatePanel.cpp
)
target_link_libraries(vault_heist PRIVATE
    vault_core
    SFML::Graphics
    SFML::Window
    SFML::Audio
    SFML::System
    SFML::Main
)
target_compile_definitions(vault_heist PRIVATE VAULT_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")

add_executable(vault_tests tests/AlgorithmTests.cpp)
target_link_libraries(vault_tests PRIVATE vault_core)
enable_testing()
add_test(NAME vault_algorithm_tests COMMAND vault_tests)
