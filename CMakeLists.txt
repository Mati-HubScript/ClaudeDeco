cmake_minimum_required(VERSION 3.21)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

project(AIDecorator VERSION 1.0.0)

add_library(${PROJECT_NAME} SHARED
    src/main.cpp
    src/SettingsManager.cpp
    src/UIManager.cpp
    src/EditorIntegration.cpp
    src/OpenRouterProvider.cpp
    src/AIManager.cpp
    src/ObjectSheet.cpp
    src/Catalog.cpp
    src/PromptBuilder.cpp
    src/JSONParser.cpp
    src/DecorationGenerator.cpp
    src/Zone.cpp
    src/UndoManager.cpp
)

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "Define la variable de entorno GEODE_SDK")
endif()

add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)

setup_geode_mod(${PROJECT_NAME})
