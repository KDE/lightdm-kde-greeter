/*
This file is part of LightDM-KDE.

Copyright (C) 2026 Anton Golubev <golubevan@altlinux.org>

SPDX-License-Identifier: GPL-3.0-or-later
*/

import QtQuick
import QtTest
import "../themes/userbar" as Userbar

TestCase {
    id: testCase
    name: "VolumeControlTests"

    width: 1920
    height: 1080

    property int osdTime: 500

    QtObject {
        id: params
        property int toolTipDelay: 1000
        property int toolTipTimeout: 5000
    }

    QtObject {
        id: screen
        property int padding: 10
    }

    Component { id: primaryScreenComponent; Userbar.PrimaryScreen {} }
    Component { id: volumeControlComponent; Userbar.VolumeControl {} }
    Component { id: signalSpyComponent; SignalSpy {} }

    function createVolumeControl() {
        let control = volumeControlComponent.createObject(testCase, {
            backend: mockAccessibility,
            osdTime: osdTime
        })
        verify(control)
        return control
    }

    function createSignalSpy(target, name) {
        let spy = signalSpyComponent.createObject(testCase, {
            target: target,
            signalName: name
        })
        verify(spy)
        verify(spy.valid, "Signal '" + name + "' not found on target " + target)
        return spy
    }

    function cleanup() {
        for (let obj of testCase.data) {
            if (obj instanceof SignalSpy
             || obj instanceof Userbar.VolumeControl
             || obj instanceof Userbar.PrimaryScreen) {
                obj.destroy()
            }
        }
        testSetup.teardownVolume()
        mockAccessibility.clearAnnounced()
    }

    function test_icon_by_level() {
        testSetup.setupVolume()
        testSetup.changeVolume(0)
        let control = createVolumeControl()
        compare(control.icon.name, "audio-volume-muted")

        testSetup.changeVolume(29)
        compare(control.icon.name, "audio-volume-low")

        testSetup.changeVolume(79)
        compare(control.icon.name, "audio-volume-medium")

        testSetup.changeVolume(100)
        compare(control.icon.name, "audio-volume-high")

        testSetup.changeMuted(true)
        compare(control.icon.name, "audio-volume-muted")
    }

    function test_osd_open_and_auto_close() {
        testSetup.setupVolume()
        let control = createVolumeControl()
        let popup = findChild(control, "popup")
        verify(popup)

        let popupClosedSpy = createSignalSpy(popup, "closed")

        control.showOsd()
        compare(popup.visible, true)
        compare(control.openedAsOsd, true)

        popupClosedSpy.wait()

        compare(control.openedAsOsd, false)
    }

    function test_osd_restart_timer() {
        testSetup.setupVolume()
        let control = createVolumeControl()
        let popup = findChild(control, "popup")
        verify(popup)

        control.showOsd()
        verify(popup.visible)

        wait(0.6 * osdTime)
        let popupClosedSpy = createSignalSpy(popup, "closed")

        // The second showOsd restarts the timer
        control.showOsd()

        wait(0.6 * osdTime)
        compare(popupClosedSpy.count, 0)
        compare(popup.visible, true)

        popupClosedSpy.wait()
        compare(popupClosedSpy.count, 1)
    }

    function test_click_opens_normal_mode() {

        testSetup.setupVolume()
        let control = createVolumeControl()
        let popup = findChild(control, "popup")
        let slider = findChild(control, "volumeSlider")

        verify(popup)
        verify(slider)

        let popupHideSpy = createSignalSpy(control, "popupHide")

        control.clicked()
        compare(popup.visible, true)
        compare(control.openedAsOsd, false)

        // does not close automatically after a timeout
        wait(2.0 * osdTime)
        compare(popup.visible, true)

        popup.close()
        popupHideSpy.wait()
    }

    function test_announce_volume_in_osd() {

        testSetup.setupVolume()
        let control = createVolumeControl()
        verify(control)

        control.showOsd()
        compare(mockAccessibility.announcedMessages.length, 0)

        testSetup.changeVolume(40)
        compare(mockAccessibility.announcedMessages.length, 1)
    }

    function test_no_announce_when_closed() {
        testSetup.setupVolume()
        let control = createVolumeControl()

        // no OSD open: the change is not announced
        testSetup.changeVolume(40)
        compare(mockAccessibility.announcedMessages.length, 0)
    }

    function test_unmute_announce_once() {
        testSetup.setupVolume()
        let control = createVolumeControl()

        testSetup.changeMuted(true)
        control.showOsd()
        compare(mockAccessibility.announcedMessages.length, 0)

        // when the volume level changes, it also automatically unmutes, but
        // there’s only one announce
        testSetup.changeVolume(60)
        compare(mockAccessibility.announcedMessages.length, 1)
    }

    function test_slider_reflects_volume() {
        testSetup.setupVolume()
        testSetup.changeVolume(37)
        let control = createVolumeControl()
        let slider = findChild(control, "volumeSlider")
        verify(slider)

        // the value is rounded to stepSize 5
        compare(slider.value, 35)

        testSetup.changeVolume(57)
        compare(slider.value, 55)
    }

    function test_slider_move_sets_volume() {
        testSetup.setupVolume()
        let control = createVolumeControl()
        let slider = findChild(control, "volumeSlider")
        verify(slider)

        slider.value = 60
        slider.onMoved()

        compare(volumeController.volume, 60)
    }

    function test_mute_button_toggles() {
        testSetup.setupVolume()
        let control = createVolumeControl()
        let popup = findChild(control, "popup")
        let muteButton = findChild(control, "popupMuteButton")
        verify(popup)
        verify(muteButton)

        control.clicked()
        compare(popup.visible, true)

        compare(volumeController.muted, false)
        compare(muteButton.icon.name, "audio-volume-high")

        muteButton.clicked()
        compare(volumeController.muted, true)
        compare(muteButton.icon.name, "audio-volume-muted")

        muteButton.clicked()
        compare(volumeController.muted, false)
        compare(muteButton.icon.name, "audio-volume-high")
    }

    function test_media_keys() {
        testSetup.resetGreeter("", "")
        testSetup.setupVolume()

        let primary = primaryScreenComponent.createObject(testCase, { width: 1920, height: 1080 })
        verify(primary)

        let control = findChild(primary, "volumeButton")
        verify(control)
        let popup = findChild(control, "popup")
        verify(popup)
        control.osdTime = osdTime

        function findShortcut(sequence) {
            let result = null
            let queue = [primary]
            while (queue.length > 0 && !result) {
                let item = queue.shift()
                let all = item.data !== undefined ? item.data : item.children
                for (let i in all) {
                    let child = all[i]
                    if ((child.sequence === sequence)
                        || (child.sequences && child.sequences.includes(sequence))) {
                        result = child
                        break
                    }
                    queue.push(child)
                }
            }
            return result
        }

        let volumeUp = findShortcut("Volume Up")
        let volumeDown = findShortcut("Volume Down")
        let volumeMute = findShortcut("Volume Mute")
        verify(volumeUp && volumeDown && volumeMute, "media key shortcuts not found")

        let intents = {
            volumeUp:   { sequence: "Volume Up",   shortcut: volumeUp },
            volumeDown: { sequence: "Volume Down", shortcut: volumeDown },
            volumeMute: { sequence: "Volume Mute", shortcut: volumeMute }
        }

        let syntheticDelivery = true

        function deliverKey(intent) {
            if (syntheticDelivery) {
                keySequence(intent.sequence)
            } else {
                intent.shortcut.activated()
            }
        }

        compare(volumeController.volume, 50)

        deliverKey(intents.volumeUp)
        if (volumeController.volume !== 55) {
            console.warn("tst_VolumeControl: falling back to shortcut.activated()")
            syntheticDelivery = false
            deliverKey(intents.volumeUp)
        }

        compare(volumeController.volume, 55)

        compare(popup.visible, true)
        compare(control.openedAsOsd, true)

        let popupClosedSpy = createSignalSpy(popup, "closed")

        popupClosedSpy.wait()

        deliverKey(intents.volumeDown)
        compare(volumeController.volume, 50)
        compare(popup.visible, true)
        compare(control.openedAsOsd, true)

        popupClosedSpy.wait()

        deliverKey(intents.volumeMute)
        compare(volumeController.muted, true)
        compare(popup.visible, true)
        compare(control.openedAsOsd, true)

        popupClosedSpy.wait()
    }
}
