set(CORE_SOURCES
    session-manager/session-manager.h session-manager/session-manager.cpp
    plugin-manager/plugin-manager.h plugin-manager/plugin-manager.cpp
    protocol-interface/session-interface.h
    protocol-interface/plugin-interface.h
    terminal-engine/terminal-buffer.h terminal-engine/terminal-buffer.cpp
    terminal-engine/ansi-parser.h terminal-engine/ansi-parser.cpp
    terminal-engine/terminal-renderer.h terminal-engine/terminal-renderer.cpp
)

qt_add_qml_module(cosmonix-core
    URI "Cosmonix.Modules.Core"
    VERSION 1.0
    RESOURCE_PREFIX /
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml-plugin-output/Cosmonix/Modules/Core
    SOURCES
        ${CORE_SOURCES}
)

target_link_libraries(cosmonix-core PUBLIC Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::Concurrent)
target_include_directories(cosmonix-core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(cosmonix-core PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}/protocol-interface
    ${CMAKE_CURRENT_SOURCE_DIR}/session-manager
    ${CMAKE_CURRENT_SOURCE_DIR}/plugin-manager
    ${CMAKE_CURRENT_SOURCE_DIR}/terminal-engine
)
