
set(QML_MODULES
    main.qml
    screens/ScreenHome.qml
    screens/ScreenTerminal.qml
    popups/PopupConnections.qml
    popups/PopupSettings.qml
    components/core/Toaster/Toast.qml
    components/core/CoreButton.qml
    components/core/CoreIcon.qml
    components/core/CoreInput.qml
    components/core/CoreScrollBar.qml
    components/core/ToolbarButton.qml
    components/application/Layout/NavigationBar/NavigationItem.qml
    components/application/Layout/NavigationBar/NavigationBar.qml
    components/application/Layout/QuickConnectbar/QuickConnectBar.qml
    components/application/Layout/SessionView/SessionView.qml
    components/application/Layout/SidePanel/SidePanel.qml
    components/application/Layout/SidePanel/Views/SftpTreeView.qml
)

set(SINGLETON_QML_MODULES
    components/core/Permissions/Permissions.qml
    components/core/Toaster/ToastManager.qml
    components/core/NavigationManager/NavigationManager.qml
    components/core/ThemeProvider/ThemeProvider.qml
)
set_source_files_properties(${SINGLETON_QML_MODULES} PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

# Set TypeNames for singletons
set_source_files_properties(components/core/Toaster/ToastManager.qml PROPERTIES QT_QML_SOURCE_TYPENAME Toaster)
set_source_files_properties(components/core/ThemeProvider/ThemeProvider.qml PROPERTIES QT_QML_SOURCE_TYPENAME Theme)

qt_add_library(qml-frontend STATIC)
qt_add_qml_module(qml-frontend
    URI "Cosmonix.Components"
    VERSION 1.0
    RESOURCE_PREFIX /
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml-plugin-output/Cosmonix/Components

    QML_FILES
        ${QML_MODULES}
        ${SINGLETON_QML_MODULES}
)
