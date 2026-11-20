/*
This file is part of LightDM-KDE.

Copyright (C) 2026 Anton Golubev <golubevan@altlinux.org>

SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "volumecontroller.h"

#ifndef MOCK_INCLUDES
    #include <PulseAudioQt/Context>
    #include <PulseAudioQt/Server>
    #include <PulseAudioQt/Sink>
#else
    #include "mock_pulseaudioqt.h"
#endif

#include <pulse/volume.h>

VolumeController::VolumeController(QObject *parent)
    : QObject(parent)
{
    auto context = PulseAudioQt::Context::instance();
    if (context) {
        connect(context, &PulseAudioQt::Context::stateChanged,
                this, &VolumeController::onContextStateChanged);
        onContextStateChanged();
    }
}

int VolumeController::volume() const
{
    if (!m_sink) {
        return 0;
    }
    return qRound(100.0 * m_sink->volume() / PA_VOLUME_NORM);
}

void VolumeController::setVolume(int percent)
{
    if (!m_sink) {
        return;
    }
    percent = qBound(0, percent, 100);
    const qint64 volume = qRound(static_cast<double>(PA_VOLUME_NORM) * percent / 100.0);

    if (m_sink->volume() == volume && percent == 100) {
        // If mute is active at 100% volume and we press volume up, no volume
        // level change event occurs, but we still want mute to be disabled.
        m_sink->setMuted(false);
    } else {
        m_sink->setVolume(volume);
    }
}

bool VolumeController::muted() const
{
    return m_sink ? m_sink->isMuted() : false;
}

void VolumeController::setMuted(bool muted)
{
    if (!m_sink) {
        return;
    }

    // maintain the invariant that volume == 0 means muted
    if (!muted && volume() == 0) return;

    m_sink->setMuted(muted);
}

void VolumeController::onContextStateChanged()
{
    auto context = PulseAudioQt::Context::instance();
    if (!context || context->state() != PulseAudioQt::Context::State::Ready) {
        detachFromSink();
        return;
    }

    auto server = context->server();
    if (server) {
        connect(server, &PulseAudioQt::Server::defaultSinkChanged,
                this, &VolumeController::onDefaultSinkChanged, Qt::UniqueConnection);
        onDefaultSinkChanged(server->defaultSink());
    }
}

void VolumeController::onDefaultSinkChanged(PulseAudioQt::Sink *sink)
{
    attachToSink(sink);
}

void VolumeController::attachToSink(PulseAudioQt::Sink *sink)
{
    if (m_sink == sink) {
        return;
    }
    detachFromSink();
    m_sink = sink;
    if (m_sink) {
        connect(m_sink, &PulseAudioQt::VolumeObject::volumeChanged,
                this, &VolumeController::onSinkVolumeChanged);
        connect(m_sink, &PulseAudioQt::VolumeObject::mutedChanged,
                this, &VolumeController::onSinkMutedChanged);
    }
    updateProperties();
}

void VolumeController::detachFromSink()
{
    if (m_sink) {
        disconnect(m_sink, nullptr, this, nullptr);
    }
    m_sink = nullptr;
    updateProperties();
}

void VolumeController::onSinkVolumeChanged()
{
    Q_EMIT volumeChanged(volume());

    // Call setMuted in the callback to avoid races between volumeChanged and
    // mutedChanged when mute changes due to volume sets to and from 0
    if (volume() > 0 && m_sink->isMuted()) {
        m_sink->setMuted(false);
    } else if (volume() == 0) {
        m_sink->setMuted(true);
    }
}

void VolumeController::onSinkMutedChanged()
{
    Q_EMIT mutedChanged(muted());
}

void VolumeController::updateProperties()
{
    Q_EMIT volumeChanged(volume());
    Q_EMIT mutedChanged(muted());
}
