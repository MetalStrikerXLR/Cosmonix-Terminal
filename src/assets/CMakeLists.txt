qt_add_library(assets STATIC)
qt_add_qml_module(assets
    URI "Cosmonix.Assets"
    VERSION 1.0
    RESOURCE_PREFIX /
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml-plugin-output/Cosmonix/Assets

    RESOURCES
        fonts/din-condensed-bold.ttf
        fonts/din-next-lt-alabic-bold.ttf
        fonts/din-next-lt-alabic-regular.ttf
        fonts/din-next-lt-pro-bold.otf
        fonts/din-next-lt-pro-medium.otf
        fonts/din-next-lt-pro-regular.otf
        
        icons/navigation/terminal.svg
        icons/navigation/bookmark.svg
        icons/navigation/folder-network.svg
        icons/navigation/settings.svg
        
        icons/logo.ico
        images/logo.png
        
        icons/actions/add.svg
        icons/actions/close.svg
        icons/actions/search.svg
        icons/actions/arrow-up.svg
        icons/actions/arrow-down.svg
        icons/actions/back.svg
        icons/actions/delete.svg
        icons/actions/edit.svg
        icons/actions/new.svg
        icons/actions/refresh.svg
        icons/actions/copy.svg
        icons/actions/clear.svg
        icons/actions/download.svg
        icons/actions/export.svg
        icons/actions/import.svg
        icons/actions/paste.svg
        icons/actions/select-all.svg

        icons/protocol/ssh.svg
        icons/protocol/serial.svg
        icons/protocol/sftp.svg
        icons/protocol/telnet.svg
)
