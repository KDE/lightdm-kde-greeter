/*
This file is part of LightDM-KDE.

Copyright 2011, 2012 David Edmundson <kde@davidedmundson.co.uk>
Copyright (C) 2021 Aleksei Nikiforov <darktemplar@basealt.ru>
Copyright (C) 2022-2026 Anton Golubev <golubevan@basealt.ru>

SPDX-License-Identifier: GPL-3.0-or-later
*/
#include "greetercore.h"

#include <QApplication>
#include <QDebug>
#include <QDir>
#include <QHostInfo>
#include <QPainter>
#include <QPixmap>
#include <QProcess>
#include <QQmlContext>
#include <QQmlApplicationEngine>
#include <QQuickView>
#include <QScreen>
#include <QStandardPaths>
#include <QUrl>
#include <QWidget>
#include <QLoggingCategory>

#include <KConfig>
#include <KConfigGroup>
#include <KQuickIconProvider>
#include <KLocalizedString>
#include <Plasma/Theme>

#include <QLightDM/Power>

#include "extrarowproxymodel.h"
#include "faceimageprovider.h"
#include "configwrapper.h"
#include "sessionsmodel.h"
#include "usersmodel.h"
#include "connectionsmodel.h"
#include "screensmodel.h"
#include "greeterwrapper.h"
#include "cursor.h"
#include "keyboard/KeyboardModel.h"
#include "volumecontroller.h"

#include <config.h>

static const QLoggingCategory lc("GreeterCore");
using namespace Qt::StringLiterals;

GreeterCore::GreeterCore(QQmlApplicationEngine &engine)
    : m_greeter(new GreeterWrapper(this))
{
    engine.addImageProvider(QStringLiteral("icon"), new KQuickIconProvider);

    UsersModel *usersModel = new UsersModel(this);

    const QStringList lastUsers = m_greeter->lastLoggedInUsers();
    const QStringList lastSessions = m_greeter->lastLoggedInSessions();

    auto sessionFromHistory = [&lastUsers, &lastSessions](const QString &name) {
        const int idx = lastUsers.indexOf(name);
        if (idx >= 0 && !lastSessions.at(idx).isEmpty()) {
            return lastSessions.at(idx);
        }
        return QString();
    };

    if (m_greeter->hasGuestAccountHint()) {
        usersModel->addUser(m_greeter->guestLoginName(), sessionFromHistory(m_greeter->guestLoginName()));
    }

    // add the last logged in users to the model, if they are not present in
    // the model (perhaps these are domain users).
    for (int i = 0; i < lastUsers.size(); ++i) {
        usersModel->addUser(lastUsers[i], lastSessions[i]);
    }

    const QString selectUser = m_greeter->selectUserHint();
    if (!selectUser.isEmpty()) {
        usersModel->addUser(selectUser, sessionFromHistory(selectUser));
    }

    qmlRegisterUncreatableMetaObject(ConnectionEnum::staticMetaObject, "ConnectionEnum", 1, 0, "ConnectionEnum", QStringLiteral("Error: only enums"));
    qRegisterMetaType<ConnectionEnum::Action>();

    engine.addImageProvider(QStringLiteral("face"), new FaceImageProvider(usersModel));

    auto keyboardBackendType = m_greeter->getPlatformName() == u"wayland"_s
        ? KeyboardModel::BackendType::KWIN
        : KeyboardModel::BackendType::XCB;
    auto keyboard = new KeyboardModel(keyboardBackendType, this);

    KConfig config(QStringLiteral(LIGHTDM_CONFIG_DIR "/lightdm-kde-greeter.conf"));
    KConfigGroup configGroup = config.group(QStringLiteral("greeter"));
    m_enableRootImageApp = configGroup.readEntry("enable-root-image-app", "false") == QStringLiteral("true");
    QString theme = configGroup.readEntry("theme-name", "userbar");
    QUrl source { QStandardPaths::locate(QStandardPaths::AppDataLocation, QStringLiteral("themes/") + theme + QStringLiteral("/main.qml")) };
    auto cursor = new Cursor(this);

    if (source.isEmpty())
    {
        qCritical() << "Cannot find QML file for" << theme << "theme. Falling back to \"userbar\" theme.";
        theme = QStringLiteral("userbar");
        source = QUrl(QStandardPaths::locate(QStandardPaths::AppDataLocation, QStringLiteral("themes/userbar/main.qml")));
        if (source.isEmpty()) {
            qFatal("Cannot find QML file for \"userbar\" theme. Something is wrong with this installation. Aborting.");
        }
    }

    const bool isFallbackSession = qgetenv("LIGHTDM_USING_FALLBACK_GREETER") == "1";

    auto screensModel = new ScreensModel(this);
    connect(qGuiApp, &QGuiApplication::focusWindowChanged, screensModel, &ScreensModel::maintainFocusedWindow);

    qDebug() << "Loading" << source;

    engine.rootContext()->setContextProperty(QStringLiteral("config"), new ConfigWrapper(QStringLiteral("lightdm_theme_") + theme, this));
    engine.rootContext()->setContextProperty(QStringLiteral("generalConfig"), new ConfigWrapper(QStringLiteral("greeter"), this));
    engine.rootContext()->setContextProperty(QStringLiteral("mouseCursor"), cursor);
    engine.rootContext()->setContextProperty(QStringLiteral("greeter"), m_greeter);
    engine.rootContext()->setContextProperty(QStringLiteral("usersModel"), usersModel);
    engine.rootContext()->setContextProperty(QStringLiteral("connectionsModel"), new ConnectionsModel(this));
    engine.rootContext()->setContextProperty(QStringLiteral("keyboard"), keyboard);
    engine.rootContext()->setContextProperty(QStringLiteral("sessionsModel"), new SessionsModel(this));
    engine.rootContext()->setContextProperty(QStringLiteral("screensModel"), screensModel);
    engine.rootContext()->setContextProperty(QStringLiteral("power"), new QLightDM::PowerInterface(this));
    engine.rootContext()->setContextProperty(QStringLiteral("plasmaTheme"), new Plasma::Theme(this));
    engine.rootContext()->setContextProperty(QStringLiteral("defaultWallpaper"), QStringLiteral(GREETER_DEFAULT_WALLPAPER));
    engine.rootContext()->setContextProperty(QStringLiteral("localHostName"), QHostInfo::localHostName());
    engine.rootContext()->setContextProperty(QStringLiteral("isFallbackSession"), isFallbackSession);
    engine.rootContext()->setContextProperty(QStringLiteral("volumeController"), new VolumeController(this));

    engine.load(source);

    connect(m_greeter, &GreeterWrapper::aboutToLogin, this, &GreeterCore::setRootImage);
}

GreeterCore::~GreeterCore()
{
}

static QPixmap grabScreens()
{
    QPixmap result;

    QList<QScreen*> screens = QGuiApplication::screens();
    if (screens.isEmpty()) return result;

    struct Rag {
        QPoint pos;
        QPixmap pixmap;
    };
    QList<Rag> rags;
    rags.reserve(screens.size());

    QRect whole;
    for (const auto &screen : screens) {
        QRect g = screen->geometry();
        whole |= g;
        QPixmap pix = screen->grabWindow();
        rags.push_back({ g.topLeft(), pix });
    }
    if (whole.isNull()) return result;

    result = QPixmap(whole.size());
    QPainter painter(&result);
    result.fill(Qt::black);
    for (const auto &rag : rags) {
        painter.drawPixmap(rag.pos, rag.pixmap);
    }

    return result;
}

void GreeterCore::setRootImage()
{
    if (!m_enableRootImageApp) return;

    QPixmap pix = grabScreens();
    if (pix.isNull()) {
        qCWarning(lc,) << "Failed to get root image";
        return;
    }

    QProcess process;
    process.start(QStandardPaths::findExecutable(QStringLiteral("lightdm-kde-greeter-rootimage"), QStringList { QStringLiteral(LIBEXEC_DIR) }),
        QStringList(), QIODevice::WriteOnly);
    pix.save(&process, "xpm"); //write pixmap to rootimage
    process.closeWriteChannel();
    process.waitForFinished();
}
