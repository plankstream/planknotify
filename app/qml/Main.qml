// SPDX-FileCopyrightText: 2026 PlankNotify contributors
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick

import org.kde.bigscreen.ui as BigscreenUI

import io.github.plankstream.planknotify

// The settings, for the remote: whether notifications show, where, how big and for how long
BigscreenUI.ApplicationWindow {
    id: root

    width: 1280
    height: 720
    minimumWidth: 600
    minimumHeight: 500
    visible: true
    title: i18n("PlankNotify")

    readonly property list<BigscreenUI.Page> pages: [
        SettingsPage { id: settingsPage }
    ]
    initialPage: settingsPage

    // The part that shows notifications runs in the background; make sure it does, in Plasma Bigscreen
    Component.onCompleted: {
        if (Config.bigscreenSession) {
            Service.startBackground();
        }
    }
}
