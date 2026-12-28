// SPDX-FileCopyrightText: 2026 PlankNotify contributors
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T

import org.kde.kirigami as Kirigami
import org.kde.bigscreen.ui as BigscreenUI

import io.github.plankstream.planknotify

BigscreenUI.ScrollablePage {
    id: root

    background: BigscreenUI.AmbientBackground {}

    // Choices are saved as they're made, so Back (Esc, or the remote's Back button) just closes it
    BigscreenUI.BackHandler.enabled: visible
    BigscreenUI.BackHandler.onActivated: Qt.quit()

    T.StackView.onActivated: {
        statusDelegate.forceActiveFocus();
        settle.restart();
    }

    // Focusing the first row scrolls to it before the rows have their places, so go back to the top
    // once it all has settled
    Timer {
        id: settle
        interval: 400
        onTriggered: {
            if (statusDelegate.activeFocus) {
                root.scrollToTop();
            }
        }
    }

    ColumnLayout {
        spacing: Kirigami.Units.smallSpacing

        BigscreenUI.KeyNavigationGroup.orientation: Qt.Vertical

        BigscreenUI.Label {
            Layout.fillWidth: true
            text: i18n("PlankNotify")
            type: BigscreenUI.Label.Section
        }
        BigscreenUI.Label {
            Layout.fillWidth: true
            Layout.bottomMargin: Kirigami.Units.largeSpacing
            text: i18n("Programs' notifications show as small cards in a corner of the TV, over whatever is playing, and go away by themselves. The remote keeps working the show behind them.")
            color: Kirigami.Theme.disabledTextColor
            wrapMode: Text.Wrap
        }

        BigscreenUI.ButtonDelegate {

            smallDescription: false
            id: statusDelegate
            Layout.fillWidth: true
            focus: true
            icon.name: "preferences-desktop-notification"
            text: i18n("Notifications")
            description: {
                if (Service.owner === "planknotify") {
                    return i18n("Shown by PlankNotify");
                } else if (Service.owner.length > 0) {
                    return i18n("Shown by %1; PlankNotify isn't needed here", Service.owner);
                } else if (Config.bigscreenSession) {
                    return i18n("Nothing shows them. Select to start PlankNotify.");
                }
                return i18n("Nothing shows them. PlankNotify starts by itself only in Plasma Bigscreen.");
            }
            onClicked: Service.startBackground()
        }

        BigscreenUI.SwitchDelegate {

            smallDescription: false
            Layout.fillWidth: true
            icon.name: "notifications"
            text: i18n("Show notifications")
            description: checked ? "" : i18n("Programs can still send them; they're dropped")
            checked: Config.enabled
            onToggled: Config.enabled = checked
        }
        BigscreenUI.ComboBoxDelegate {
            smallDescription: false
            Layout.fillWidth: true
            icon.name: "transform-move"
            text: i18n("Corner")
            model: [i18n("Top left"), i18n("Top right"), i18n("Bottom left"), i18n("Bottom right")]
            currentIndex: Config.corner
            onActivated: index => Config.corner = index
        }
        BigscreenUI.ComboBoxDelegate {
            smallDescription: false
            Layout.fillWidth: true
            icon.name: "zoom-fit-best"
            text: i18n("Size")
            model: [i18n("Small"), i18n("Medium"), i18n("Large")]
            currentIndex: Config.size
            onActivated: index => Config.size = index
        }
        BigscreenUI.ComboBoxDelegate {
            smallDescription: false
            readonly property var choices: [0, 5, 10, 20]
            Layout.fillWidth: true
            icon.name: "chronometer"
            text: i18n("Stays up for")
            model: [i18n("As long as it needs"), i18np("%1 second", "%1 seconds", 5), i18np("%1 second", "%1 seconds", 10), i18np("%1 second", "%1 seconds", 20)]
            currentIndex: Math.max(0, choices.indexOf(Config.seconds))
            onActivated: index => Config.seconds = choices[index]
        }
        BigscreenUI.ButtonDelegate {
            smallDescription: false
            Layout.fillWidth: true
            enabled: Service.owner.length > 0
            icon.name: "mail-send"
            text: i18n("Send a test notification")
            description: i18n("Shows how they look, the way any program's would")
            onClicked: Service.sendTest()
        }

        BigscreenUI.Label {
            Layout.fillWidth: true
            Layout.topMargin: Kirigami.Units.largeSpacing * 2
            text: i18n("Language")
            type: BigscreenUI.Label.Section
        }
        BigscreenUI.ComboBoxDelegate {
            smallDescription: false
            // The system's language first, then each language there's a translation for
            readonly property var choices: [{ code: "", name: i18nc("@item:inlistbox language", "System language") }].concat(Translations.languages)

            Layout.fillWidth: true
            text: i18n("Language")
            icon.name: "preferences-desktop-locale"
            model: choices
            textRole: "name"
            valueRole: "code"
            currentIndex: Math.max(0, choices.findIndex(choice => choice.code === Translations.language))
            descriptionItem.text: i18n("To add a language, put its translation (such as de.po) in %1 and restart PlankNotify. Notifications change from the next sign-in.", Translations.folder)

            onActivated: index => Translations.language = choices[index].code
        }
        BigscreenUI.ButtonDelegate {
            smallDescription: false
            Layout.fillWidth: true
            visible: Translations.restartNeeded
            icon.name: "view-refresh"
            text: i18n("Restart to change the language")
            onClicked: Translations.restart()
        }

        BigscreenUI.ButtonDelegate {

            smallDescription: false
            Layout.fillWidth: true
            icon.name: "dialog-ok-apply"
            text: i18n("Done")
            description: i18n("Your choices are saved as you make them.")
            onClicked: Qt.quit()
        }
    }
}
