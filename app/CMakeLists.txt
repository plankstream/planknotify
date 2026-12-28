qt_add_executable(planknotify
    main.cpp
    translations.cpp
    translations.h
    config.cpp
    config.h
    notifications.cpp
    notifications.h
    overlay.cpp
    overlay.h
)

ecm_add_qml_module(planknotify
    URI io.github.plankstream.planknotify
    GENERATE_PLUGIN_SOURCE
    NO_IMPORT_SCAN
    DEPENDENCIES
        QtQuick
        org.kde.bigscreen.ui
        org.kde.kirigami
)

ecm_target_qml_sources(planknotify SOURCES
    qml/Cards.qml
    qml/Main.qml
    qml/SettingsPage.qml
)

qt_add_resources(planknotify "icon"
    PREFIX "/"
    BASE ".."
    FILES ../io.github.plankstream.PlankNotify.svg
)

target_compile_definitions(planknotify PRIVATE
    PROJECT_VERSION="${PROJECT_VERSION}"
)

target_link_libraries(planknotify PRIVATE
    Qt::Core
    Qt::DBus
    Qt::Gui
    Qt::Qml
    Qt::Quick
    Qt::QuickControls2
    KF6::CoreAddons
    KF6::I18n
    KF6::I18nQml
    LayerShellQt::Interface
)

install(TARGETS planknotify ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
