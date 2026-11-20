/*
This file is part of LightDM-KDE.

Copyright (C) 2026 Anton Golubev <golubevan@altlinux.org>

SPDX-License-Identifier: GPL-3.0-or-later
*/

#ifndef MOCK_PULSEAUDIOQT_H
#define MOCK_PULSEAUDIOQT_H

#include <QObject>
#include <QPointer>
#include <QtGlobal>

namespace PulseAudioQt
{

class VolumeObject : public QObject
{
    Q_OBJECT

public:
    explicit VolumeObject(QObject *parent = nullptr)
        : QObject(parent)
        , m_volume(0)
    {
    }

    qint64 volume() const { return m_volume; }
    void setVolume(qint64 volume)
    {
        if (m_volume != volume) {
            m_volume = volume;
            Q_EMIT volumeChanged();
        }
    }

    bool isMuted() const { return m_muted; }
    void setMuted(bool muted)
    {
        if (m_muted != muted) {
            m_muted = muted;
            Q_EMIT mutedChanged();
        }
    }

Q_SIGNALS:
    void volumeChanged();
    void mutedChanged();

private:
    qint64 m_volume;
    bool m_muted = false;
};

class Sink : public VolumeObject
{
public:
    explicit Sink(QObject *parent = nullptr) : VolumeObject(parent) {}
};

class Server : public QObject
{
    Q_OBJECT

public:
    explicit Server(QObject *parent = nullptr) : QObject(parent) {}

    Sink *defaultSink() const { return m_defaultSink; }
    void setDefaultSink(Sink *sink)
    {
        if (m_defaultSink != sink) {
            m_defaultSink = sink;
            Q_EMIT defaultSinkChanged(sink);
        }
    }

Q_SIGNALS:
    void defaultSinkChanged(Sink *sink);

private:
    QPointer<Sink> m_defaultSink;
};

class Context : public QObject
{
    Q_OBJECT

public:
    enum State { Unconnected, Connecting, Authorizing, SettingName, Ready, Failed, Terminated };
    Q_ENUM(State)

    static Context *instance()
    {
        static Context context;
        return &context;
    }

    State state() const { return m_state; }
    void setState(State state)
    {
        if (m_state != state) {
            m_state = state;
            Q_EMIT stateChanged();
        }
    }

    Server *server() const { return m_server; }

Q_SIGNALS:
    void stateChanged();

private:
    Context(QObject *parent = nullptr)
        : QObject(parent)
        , m_server(new Server(this))
    {
    }

    State m_state = Unconnected;
    Server *m_server = nullptr;
};

} // namespace PulseAudioQt

#endif // MOCK_PULSEAUDIOQT_H
