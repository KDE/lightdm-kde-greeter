/*
This file is part of LightDM-KDE.

Copyright (C) 2026 Anton Golubev <golubevan@altlinux.org>

SPDX-License-Identifier: GPL-3.0-or-later
*/

#ifndef TST_VOLUMECONTROLLER_H
#define TST_VOLUMECONTROLLER_H

#include <QObject>

#include "mock_pulseaudioqt.h"

class TestVolumeController : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init();
    void cleanup();
    void testNoSink();
    void testConnectToReadyContext();
    void testSetVolumeConversionAndBounds();
    void testDefaultSinkChanged();
    void testContextNotReadyDetaches();
    void testSliderToZeroSetsMute();
    void testVolumeUpUnmutes();
    void testSetVolume100UnmutesAt100();
    void testUnmuteAtZeroIsNoOp();

private:
    PulseAudioQt::Context *context() const { return PulseAudioQt::Context::instance(); }
    PulseAudioQt::Server *server() const { return context()->server(); }
    PulseAudioQt::Sink *sink() const { return server()->defaultSink(); }
};

#endif // TST_VOLUMECONTROLLER_H
