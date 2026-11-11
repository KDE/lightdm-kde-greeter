/*
This file is part of LightDM-KDE.

Copyright (C) 2026 Anton Golubev <golubevan@altlinux.org>

SPDX-License-Identifier: GPL-3.0-or-later
*/

#ifndef VOLUMECONTROLLER_H
#define VOLUMECONTROLLER_H

#include <QObject>
#include <QPointer>

namespace PulseAudioQt
{
    class Context;
    class Sink;
}

/**
 * Controls the volume and mute state of the default audio sink.
 *
 * Exposes a QML-friendly API: volume is an integer percentage (0..100),
 * converted to/from PulseAudio's pa_volume_t scale via PA_VOLUME_NORM.
 * Follows changes of the default sink. If no sink is available the
 * properties report 0/false and setters are no-ops.
 */
class VolumeController: public QObject
{
    Q_OBJECT
    Q_PROPERTY(int volume READ volume WRITE setVolume NOTIFY volumeChanged)
    Q_PROPERTY(bool muted READ muted WRITE setMuted NOTIFY mutedChanged)

public:
    explicit VolumeController(QObject *parent = nullptr);

    int volume() const;
    void setVolume(int percent);

    bool muted() const;
    void setMuted(bool muted);

Q_SIGNALS:
    void volumeChanged(int volume);
    void mutedChanged(bool muted);

private Q_SLOTS:
    void onContextStateChanged();
    void onDefaultSinkChanged(PulseAudioQt::Sink *sink);
    void onSinkVolumeChanged();
    void onSinkMutedChanged();

private:
    void attachToSink(PulseAudioQt::Sink *sink);
    void detachFromSink();
    void updateProperties();

    QPointer<PulseAudioQt::Sink> m_sink;
};

#endif // VOLUMECONTROLLER_H
