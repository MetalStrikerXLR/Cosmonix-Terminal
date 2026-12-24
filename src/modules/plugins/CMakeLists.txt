set(PLUGIN_SOURCES
    ssh-client/ssh-plugin.h ssh-client/ssh-plugin.cpp
    ssh-client/ssh-session.h ssh-client/ssh-session.cpp
    ssh-client/sftp-client.h ssh-client/sftp-client.cpp
    ssh-client/sftp-file-model.h ssh-client/sftp-file-model.cpp
    ssh-client/sftp-transfer-model.h ssh-client/sftp-transfer-model.cpp
)

qt_add_library(cosmonix-plugins STATIC)
qt_add_qml_module(cosmonix-plugins
    URI "Cosmonix.Modules.Plugins"
    VERSION 1.0
    RESOURCE_PREFIX /
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml-plugin-output/Cosmonix/Modules/Plugins
    SOURCES
        ${PLUGIN_SOURCES}
)

target_link_libraries(cosmonix-plugins PUBLIC Qt6::Core Qt6::Concurrent cosmonix-core ssh)
target_include_directories(cosmonix-plugins INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(cosmonix-plugins PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}/ssh-client
)
