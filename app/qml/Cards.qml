// SPDX-FileCopyrightText: 2026 PlankNotify contributors
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import QtQuick.Window

import org.kde.kirigami as Kirigami

import io.github.plankstream.planknotify

// The background part: the notifications showing now, as cards in a corner, above whatever plays and
// without taking the remote. Each goes away by itself.
//
// Sizes are worked out as soon as a notification comes, while the window is still hidden: views and
// positioners only lay out in a window that shows, so the column is made to, and each card's height
// comes from its texts' own heights.
Window {
    id: root

    readonly property real screenHeight: Screen.height > 0 ? Screen.height : 1080
    readonly property real screenWidth: Screen.width > 0 ? Screen.width : 1920
    readonly property real scale: [0.85, 1, 1.2][Config.size]
    readonly property bool bottom: Config.corner >= 2
    readonly property real gap: Math.round(screenHeight / 90)

    function place(): void {
        if (Notifications.count === 0) {
            return;
        }
        column.forceLayout();
        Overlay.place(root, Config.corner, Math.round(screenWidth * 0.3 * scale), Math.max(1, Math.ceil(column.implicitHeight)));
    }

    // Placed before it shows, as the layer it's in is chosen then
    function showOrHide(): void {
        if (Notifications.count > 0) {
            place();
            visible = true;
        } else {
            visible = false;
        }
    }

    title: i18n("Notifications")
    color: "transparent"
    visible: false
    flags: Qt.FramelessWindowHint | Qt.WindowDoesNotAcceptFocus
    width: Math.round(screenWidth * 0.3 * scale)

    Connections {
        target: Config
        function onChanged(): void {
            root.place();
        }
    }
    Connections {
        target: Notifications
        function onCountChanged(): void {
            root.showOrHide();
        }
    }

    // Newest first; in a bottom corner the column is turned over, and each card back, so the newest is
    // nearest the corner there too
    Column {
        id: column

        width: root.width
        spacing: root.gap
        onImplicitHeightChanged: {
            if (root.visible) {
                root.place();
            }
        }
        transform: Scale {
            origin.y: column.height / 2
            yScale: root.bottom ? -1 : 1
        }

        move: Transition {
            NumberAnimation { property: "y"; duration: Kirigami.Units.longDuration; easing.type: Easing.OutCubic }
        }

        Repeater {
            model: Notifications

            Rectangle {
                id: card

                required property string appName
                required property string summary
                required property string body
                required property string icon
                required property bool critical
                required property int timeout
                required property int serial

                readonly property real padding: Math.round(root.screenHeight / 60 * root.scale)
                readonly property real iconSize: Math.round(root.screenHeight / 16 * root.scale)
                readonly property real lineGap: Math.round(root.screenHeight / 300)
                readonly property real textHeight: (appText.visible ? appText.implicitHeight : 0)
                    + (summaryText.visible ? lineGap + summaryText.implicitHeight : 0)
                    + (bodyText.visible ? lineGap + bodyText.implicitHeight : 0)

                width: column.width
                height: Math.ceil(Math.max(iconSize, textHeight) + padding * 2)
                radius: Kirigami.Units.cornerRadius * 3
                color: Qt.rgba(0.08, 0.08, 0.1, 0.88)
                border.width: 2
                border.color: critical ? Kirigami.Theme.negativeTextColor : Qt.rgba(1, 1, 1, 0.35)
                clip: true
                transform: Scale {
                    origin.y: card.height / 2
                    yScale: root.bottom ? -1 : 1
                }

                OpacityAnimator on opacity {
                    from: 0
                    to: 1
                    duration: Kirigami.Units.longDuration
                }

                Kirigami.Icon {
                    id: picture
                    x: card.padding
                    y: card.padding
                    width: card.iconSize
                    height: card.iconSize
                    source: card.icon
                    fallback: "preferences-desktop-notification"
                }

                Text {
                    id: appText
                    x: picture.x + picture.width + card.padding
                    y: card.padding
                    width: card.width - x - card.padding
                    visible: text.length > 0
                    color: Qt.rgba(1, 1, 1, 0.7)
                    elide: Text.ElideRight
                    font.pixelSize: Math.max(14, root.screenHeight / 48 * root.scale)
                    font.weight: Font.DemiBold
                    textFormat: Text.PlainText
                    text: card.appName
                }
                Text {
                    id: summaryText
                    x: appText.x
                    y: appText.visible ? appText.y + appText.implicitHeight + card.lineGap : card.padding
                    width: appText.width
                    visible: text.length > 0
                    color: "white"
                    wrapMode: Text.Wrap
                    maximumLineCount: 2
                    elide: Text.ElideRight
                    font.pixelSize: Math.max(18, root.screenHeight / 30 * root.scale)
                    font.weight: Font.DemiBold
                    textFormat: Text.PlainText
                    text: card.summary
                }
                Text {
                    id: bodyText
                    x: appText.x
                    y: summaryText.visible ? summaryText.y + summaryText.implicitHeight + card.lineGap : summaryText.y
                    width: appText.width
                    visible: text.length > 0
                    color: Qt.rgba(1, 1, 1, 0.9)
                    wrapMode: Text.Wrap
                    maximumLineCount: 4
                    elide: Text.ElideRight
                    font.pixelSize: Math.max(16, root.screenHeight / 38 * root.scale)
                    textFormat: Text.StyledText
                    text: card.body
                }

                // Shrinks to nothing as the time runs out
                Rectangle {
                    anchors.left: parent.left
                    anchors.bottom: parent.bottom
                    anchors.leftMargin: parent.radius
                    width: parent.width - parent.radius * 2
                    height: Math.max(4, root.screenHeight / 220)
                    radius: height / 2
                    color: Kirigami.Theme.highlightColor
                    transform: Scale {
                        id: countdownScale
                        origin.x: 0
                    }
                    NumberAnimation {
                        id: countdown
                        target: countdownScale
                        property: "xScale"
                        from: 1
                        to: 0
                        duration: card.timeout
                    }
                }
                Component.onCompleted: countdown.restart()
                onSerialChanged: countdown.restart()
            }
        }
    }
}
