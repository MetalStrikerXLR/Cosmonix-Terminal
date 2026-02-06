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
)
