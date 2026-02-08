
set(QML_MODULES
    main.qml
    screens/ScreenHome.qml
    screens/ScreenTerminal.qml
    components/core/Toaster/Toast.qml
    components/core/CInput.qml
    components/core/CButton.qml
    components/core/CIcon.qml
    components/core/CScrollBar.qml
    components/core/ConnectionDialog/ConnectionDialog.qml
    components/layout/NavigationRail.qml
    components/layout/SidePanel.qml
    components/layout/ProtocolRail.qml
    components/layout/ProtocolView.qml
    components/layout/SettingsPopup.qml
    components/layout/SftpTreeView.qml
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
