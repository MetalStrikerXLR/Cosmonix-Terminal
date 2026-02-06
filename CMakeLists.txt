cmake_minimum_required(VERSION 3.22)

set(ORG_NAME "Stackware")
set(APP_NAME "CosmonicTerminal")
set(APP_BUNDLE_IDENTIFIER "com.stackware.cosmonic")
set(PROJECT_VERSION 0.1)

project(${APP_NAME} VERSION ${PROJECT_VERSION} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)

add_compile_definitions(ORG_NAME=${ORG_NAME})
add_compile_definitions(APP_NAME=${APP_NAME})
add_compile_definitions(APP_BUNDLE_IDENTIFIER=${APP_BUNDLE_IDENTIFIER})
add_compile_definitions(PROJECT_VERSION=${PROJECT_VERSION})

# C++ visibility needed to generate symbols for upload.
# Essential for being able to symbolicate crash reports.
# See also XCODE_ATTRIBUTE_GCC_GENERATE_DEBUGGING_SYMBOLS below
set(CMAKE_CXX_VISIBILITY_PRESET default)

# Add QML import module path for QtCreator
set(QML_IMPORT_PATH ${CMAKE_BINARY_DIR}/qml-plugin-output CACHE STRING "" FORCE)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick Concurrent Network)
qt_standard_project_setup()

# qt_policy(SET QTP0001 OLD)
# qt_policy(SET QTP0002 OLD)
qt_policy(SET QTP0004 NEW)

add_subdirectory(src/app)
add_subdirectory(src/qml)
add_subdirectory(src/assets)
add_subdirectory(src/modules)
