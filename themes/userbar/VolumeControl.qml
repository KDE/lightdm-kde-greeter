/*
This file is part of LightDM-KDE.

Copyright (C) 2026 Anton Golubev <golubevan@altlinux.org>

SPDX-License-Identifier: GPL-3.0-or-later
*/

import QtQuick 2.15
import QtQuick.Controls 2.15
import org.kde.plasma.components 3.0 as PC

TooltipButton {
    id: root

    required property var backend

    caption: i18nc("Label for the volume control button", "Volume")
    icon.name: {
        if (volumeController.muted) return "audio-volume-muted"
        if (volumeController.volume < 30) return "audio-volume-low"
        if (volumeController.volume < 80) return "audio-volume-medium"
        return "audio-volume-high"
    }

    property bool deactivatedViaKeyboard: false
    property bool openedAsOsd: false
    property int gap: screen.padding
    property alias osdTime: osdTimer.interval

    onClicked: {
        openedAsOsd = false
        popup.open()
    }

    function showOsd() {
        if (!popup.visible) {
            openedAsOsd = true
            popup.open()
            osdTimer.start()
        } else if (openedAsOsd) {
            osdTimer.restart()
        }
    }

    Connections {
        target: volumeController

        function onVolumeChanged() {
            if (root.openedAsOsd && !volumeController.muted) {
                const msg = i18nc(
                    "This text is not displayed on screen - it is sent to the screen reader when volume is changed using a media key.",
                    "Volume %1%"
                ).arg(volumeController.volume)

                backend.announce(root, msg)
            }
        }

        function onMutedChanged() {
            if (root.openedAsOsd && !volumeController.muted) {
                backend.announce(root, i18nc(
                    "This text is not displayed on screen - it is sent to the screen reader when unmuted using a media key.",
                    "Unmuted, volume %1%"
                ).arg(volumeController.volume))
            }
        }
    }

    function keyEvent(event) {
        if (event.key === Qt.Key_Escape) {
            deactivatedViaKeyboard = true
        }
    }

    signal popupHide()

    Timer {
        id: osdTimer
        interval: 2000
        onTriggered: popup.close()
    }

    PC.Popup {
        id: popup
        objectName: "popup"

        onOpened: {
            if (!root.openedAsOsd) {
                volumeSlider.forceActiveFocus()
            }
        }

        x: Math.min(0, parent.parent.width - parent.x - width)
        y: parent.height + gap

        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

        onAboutToHide: {
            if (root.openedAsOsd) {
                root.openedAsOsd = false
            } else {
                root.popupHide()
            }
        }

        Row {
            id: contentRow
            spacing: gap

            Keys.onShortcutOverride: (event) => root.keyEvent(event)

            PC.ToolButton {
                id: popupMuteButton
                objectName: "popupMuteButton"

                KeyNavigation.right: volumeSlider

                icon.name: volumeController.muted ? "audio-volume-muted" : "audio-volume-high"
                hoverEnabled: true
                ToolTip.delay: params.toolTipDelay
                ToolTip.timeout: params.toolTipTimeout
                ToolTip.visible: hovered
                ToolTip.text: volumeController.muted
                    ? i18nc("Tooltip for unmute button in volume control popup", "Unmute")
                    : i18nc("Tooltip for mute button in volume control popup", "Mute")

                Keys.onReturnPressed: clicked()
                Keys.onEnterPressed: clicked()

                onClicked: {
                    volumeController.muted = !volumeController.muted
                }
            }

            PC.Slider {
                id: volumeSlider
                objectName: "volumeSlider"

                anchors.verticalCenter: parent.verticalCenter
                rightPadding: gap
                width: height * 10

                from: 0
                to: 100
                stepSize: 5
                value: Math.round(volumeController.volume / stepSize) * stepSize

                onMoved: {
                    volumeController.volume = value
                }
            }
        }
    }
}
