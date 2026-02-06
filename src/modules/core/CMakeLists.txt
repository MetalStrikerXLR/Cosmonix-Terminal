set(CORE_SOURCES
    session-manager/SessionManager.h session-manager/SessionManager.cpp
    plugin-manager/PluginManager.h plugin-manager/PluginManager.cpp
    protocol-interface/ISession.h
    protocol-interface/IProtocolPlugin.h
    terminal-engine/TerminalBuffer.h terminal-engine/TerminalBuffer.cpp
    terminal-engine/AnsiParser.h terminal-engine/AnsiParser.cpp
    terminal-engine/TerminalRenderer.h terminal-engine/TerminalRenderer.cpp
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
