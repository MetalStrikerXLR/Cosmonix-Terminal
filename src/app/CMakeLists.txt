qt_add_executable(app-${APP_NAME}
    main.cpp
)

qt_add_qml_module(app-${APP_NAME}
    URI "Cosmonix"
    VERSION 1.0
    RESOURCE_PREFIX /
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml-plugin-output/Cosmonix
    SOURCES
        init/init.cpp init/init.h
)

target_include_directories(app-${APP_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/init)

# target links are propogated from dependencies (PUBLIC)
target_link_libraries(app-${APP_NAME} PRIVATE
    Qt6::Core
    Qt6::Quick
    Qt6::Qml
    Qt6::Gui
    Qt6::Network

    # Custom libraries and modules
    assets assetsplugin
    qml-frontend qml-frontendplugin
    cosmonix-core cosmonix-coreplugin
    cosmonix-plugins cosmonix-pluginsplugin
)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
set_target_properties(app-${APP_NAME} PROPERTIES
    QT_QML_ROOT_PATH ${QML_IMPORT_PATH}
    QT_QML_IMPORT_PATH ${QML_IMPORT_PATH}

    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE

    # Build Info.plist the old way
    MACOSX_BUNDLE_BUNDLE_NAME               ${APP_NAME}
    MACOSX_BUNDLE_PRODUCT_NAME              ${APP_NAME}
    MACOSX_BUNDLE_GUI_IDENTIFIER            ${APP_BUNDLE_IDENTIFIER}
    MACOSX_BUNDLE_BUNDLE_VERSION            ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING      ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    # MACOSX_BUNDLE_COPYRIGHT                 "Copyright © 2024"

    # New Xcode attributes for General tab
    XCODE_ATTRIBUTE_PRODUCT_NAME                ${APP_NAME}
    XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER   ${APP_BUNDLE_IDENTIFIER}
    XCODE_ATTRIBUTE_CURRENT_PROJECT_VERSION     ${PROJECT_VERSION}
    XCODE_ATTRIBUTE_MARKETING_VERSION           ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    XCODE_ATTRIBUTE_ASSETCATALOG_COMPILER_APPICON_NAME  "AppIcon"
    XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY              "1"       # iPhones and iPads

    XCODE_ATTRIBUTE_INFOPLIST_KEY_CFBundleDisplayName       ${APP_NAME}
    # XCODE_ATTRIBUTE_INFOPLIST_KEY_LSApplicationCategoryType "public.utilities.travel"

    XCODE_ATTRIBUTE_GCC_GENERATE_DEBUGGING_SYMBOLS "YES"
)

if (ANDROID)
    set(QT_ANDROID_BUILD_ALL_ABIS FALSE)
    set_property(TARGET app-${APP_NAME} APPEND PROPERTY
        QT_ANDROID_PACKAGE_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/platforms/android
    )

    # Add OpenSSL Libraries
    include(FetchContent)
    FetchContent_Declare(
        android_openssl
        DOWNLOAD_EXTRACT_TIMESTAMP true
        URL https://github.com/KDAB/android_openssl/archive/refs/heads/master.zip
    )
    FetchContent_MakeAvailable(android_openssl)
    include(${android_openssl_SOURCE_DIR}/android_openssl.cmake)
    add_android_openssl_libraries(app-${APP_NAME})
endif()

if (APPLE)
    # Using absolute path for shared plist files is a Ninja bug workaround
    get_filename_component(PLATFORM_DIR ${CMAKE_CURRENT_SOURCE_DIR}/platforms ABSOLUTE)

    # Provide the launch screen and app icon asset catalog to Xcode such that they get included in copied bundles (Launch screen not used at the moment)
    set(RESOURCE_ASSETS
        # "${PLATFORM_DIR}/apple/LaunchScreen.storyboard"
        "${PLATFORM_DIR}/apple/AppIconSet.xcassets"
    )

    target_sources(app-${APP_NAME} PRIVATE ${RESOURCE_ASSETS})
    set_source_files_properties(${RESOURCE_ASSETS}
        TARGET_DIRECTORY app-${APP_NAME}
        PROPERTIES
            MACOSX_PACKAGE_LOCATION Resources
    )

    if (IOS)
        set_target_properties(app-${APP_NAME} PROPERTIES
            MACOSX_BUNDLE_INFO_PLIST    "${PLATFORM_DIR}/apple/Info.cmake.ios.plist"
            # QT_IOS_LAUNCH_SCREEN        "${PLATFORM_DIR}/apple/LaunchScreen.storyboard"
        )
    else()
        set_target_properties(app-${APP_NAME} PROPERTIES
            MACOSX_BUNDLE_INFO_PLIST    "${PLATFORM_DIR}/apple/Info.cmake.macos.plist"
        )
    endif()
endif()

include(GNUInstallDirs)
install(TARGETS app-${APP_NAME}
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
