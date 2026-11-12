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

    caption: i18nc("Label for the volume control button", "Volume")
    icon.name: volumeController.muted ? "audio-volume-muted" : "audio-volume-high"

    property bool deactivatedViaKeyboard: false
    property int gap: screen.padding
    property alias osdTime: osdTimer.interval

    onClicked: {
        popup.open()
    }

    function keyEvent(event) {
        if (event.key === Qt.Key_Escape) {
            deactivatedViaKeyboard = true
        }
    }

    signal popupHide()

    PC.Popup {
        id: popup
        objectName: "popup"

        onOpened: volumeSlider.forceActiveFocus()

        x: Math.min(0, parent.parent.width - parent.x - width)
        y: parent.height + gap

        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
        onAboutToHide: root.popupHide()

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
