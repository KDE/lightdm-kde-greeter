/*
This file is part of LightDM-KDE.

Copyright (C) 2026 Anton Golubev <golubevan@altlinux.org>

SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "tst_VolumeController.h"
#include "volumecontroller.h"

#include <QtTest>
#include <pulse/volume.h>

using namespace PulseAudioQt;

void TestVolumeController::init()
{
    // detach the previous test's sink before creating a new one, so that no
    // controller left over from an earlier test reacts to this test's changes
    server()->setDefaultSink(nullptr);

    auto *s = new Sink(server());
    s->setVolume(PA_VOLUME_NORM / 2);

    // ready first, then the sink: the controller reads the current default
    // sink directly on stateChanged, so the order must mirror a real server
    context()->setState(Context::State::Ready);
    server()->setDefaultSink(s);
}

void TestVolumeController::cleanup()
{
    server()->setDefaultSink(nullptr);
    context()->setState(Context::State::Unconnected);
}

void TestVolumeController::testNoSink()
{
    // detach the sink created in init(): this test covers the no-sink case
    server()->setDefaultSink(nullptr);

    VolumeController controller;

    QCOMPARE(controller.volume(), 0);
    QVERIFY(!controller.muted());

    QSignalSpy volumeSpy(&controller, &VolumeController::volumeChanged);
    QSignalSpy mutedSpy(&controller, &VolumeController::mutedChanged);

    controller.setVolume(50);
    controller.setMuted(true);

    QCOMPARE(volumeSpy.count(), 0);
    QCOMPARE(mutedSpy.count(), 0);
}

void TestVolumeController::testConnectToReadyContext()
{
    VolumeController controller;

    QCOMPARE(controller.volume(), 50);
    QVERIFY(!controller.muted());
}

void TestVolumeController::testSetVolumeConversionAndBounds()
{
    VolumeController controller;

    controller.setVolume(25);
    QCOMPARE(sink()->volume(), qint64(PA_VOLUME_NORM) / 4);

    controller.setVolume(150);
    QCOMPARE(sink()->volume(), PA_VOLUME_NORM);
    QCOMPARE(controller.volume(), 100);

    controller.setVolume(-10);
    QCOMPARE(sink()->volume(), qint64(0));
    QCOMPARE(controller.volume(), 0);
}

void TestVolumeController::testDefaultSinkChanged()
{
    VolumeController controller;
    QCOMPARE(controller.volume(), 50);

    auto *old = sink();
    Sink other(server());
    other.setVolume(PA_VOLUME_NORM);
    server()->setDefaultSink(&other);

    QCOMPARE(controller.volume(), 100);

    // the old sink is no longer observed
    old->setVolume(0);
    QCOMPARE(controller.volume(), 100);
}

void TestVolumeController::testContextNotReadyDetaches()
{
    VolumeController controller;
    QCOMPARE(controller.volume(), 50);
    controller.setMuted(true);

    context()->setState(Context::State::Unconnected);

    // no sink state
    QCOMPARE(controller.volume(), 0);
    QVERIFY(!controller.muted());

    // the sink is no longer observed while detached:
    // change the device volume, the controller must not pick it up
    QSignalSpy volumeSpy(&controller, &VolumeController::volumeChanged);
    sink()->setVolume(PA_VOLUME_NORM);
    QCOMPARE(volumeSpy.count(), 0);
    QCOMPARE(controller.volume(), 0);
}

void TestVolumeController::testSliderToZeroSetsMute()
{
    VolumeController controller;

    QSignalSpy mutedSpy(&controller, &VolumeController::mutedChanged);

    sink()->setVolume(0);

    QVERIFY(sink()->isMuted());
    QCOMPARE(controller.volume(), 0);
    QVERIFY(controller.muted());
    QCOMPARE(mutedSpy.count(), 1);
}

void TestVolumeController::testVolumeUpUnmutes()
{
    VolumeController controller;

    sink()->setMuted(true);
    QVERIFY(controller.muted());

    QSignalSpy mutedSpy(&controller, &VolumeController::mutedChanged);

    controller.setVolume(30);

    QVERIFY(!sink()->isMuted());
    QVERIFY(!controller.muted());
    QCOMPARE(mutedSpy.count(), 1);
}

void TestVolumeController::testSetVolume100UnmutesAt100()
{
    VolumeController controller;

    controller.setVolume(100);
    controller.setMuted(true);
    QCOMPARE(controller.volume(), 100);
    QVERIFY(controller.muted());

    QSignalSpy volumeSpy(&controller, &VolumeController::volumeChanged);
    QSignalSpy mutedSpy(&controller, &VolumeController::mutedChanged);

    // the volume level does not change, so no volumeChanged is emitted,
    // but the sink must still be unmuted
    controller.setVolume(100);

    QCOMPARE(controller.volume(), 100);
    QVERIFY(!controller.muted());
    QCOMPARE(volumeSpy.count(), 0);
    QCOMPARE(mutedSpy.count(), 1);
}

void TestVolumeController::testUnmuteAtZeroIsNoOp()
{
    VolumeController controller;

    sink()->setVolume(0);
    QVERIFY(controller.muted());

    QSignalSpy mutedSpy(&controller, &VolumeController::mutedChanged);

    controller.setMuted(false);

    // the sink is not unmuted while its volume is zero
    QVERIFY(sink()->isMuted());
    QCOMPARE(mutedSpy.count(), 0);
}

#include "tst_VolumeController.moc"
