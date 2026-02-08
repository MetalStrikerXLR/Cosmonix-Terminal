set(PLUGIN_SOURCES
    ssh-client/SSHPlugin.h ssh-client/SSHPlugin.cpp
    ssh-client/SSHSession.h ssh-client/SSHSession.cpp
    ssh-client/SftpClient.h ssh-client/SftpClient.cpp
    ssh-client/SftpFileModel.h ssh-client/SftpFileModel.cpp
    ssh-client/SftpTransferModel.h ssh-client/SftpTransferModel.cpp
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
