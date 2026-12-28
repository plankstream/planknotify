// SPDX-FileCopyrightText: 2026 PlankNotify contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "config.h"

#include <QFileInfo>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

namespace
{
QString configPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + u"/planknotifyrc"_s;
}
}

Config::Config(QObject *parent)
    : QObject(parent)
    , m_settings(configPath(), QSettings::IniFormat)
{
    // The file is replaced rather than written in place, so it's watched again after each change
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, [this] {
        watch();
        m_settings.sync();
        Q_EMIT changed();
    });
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, [this] {
        if (QFileInfo::exists(configPath())) {
            watch();
            m_settings.sync();
            Q_EMIT changed();
        }
    });
    watch();
}

void Config::watch()
{
    const QString path = configPath();
    const QString folder = QFileInfo(path).path();
    if (QFileInfo::exists(path)) {
        if (!m_watcher.files().contains(path)) {
            m_watcher.addPath(path);
        }
        if (m_watcher.directories().contains(folder)) {
            m_watcher.removePath(folder);
        }
    } else if (!m_watcher.directories().contains(folder)) {
        m_watcher.addPath(folder);
    }
}

void Config::setValue(const QString &key, const QVariant &value)
{
    if (m_settings.value(key) == value) {
        return;
    }
    m_settings.setValue(key, value);
    m_settings.sync();
    watch();
    Q_EMIT changed();
}

bool Config::enabled() const
{
    return m_settings.value(u"Notifications/Enabled"_s, true).toBool();
}

void Config::setEnabled(bool value)
{
    setValue(u"Notifications/Enabled"_s, value);
}

int Config::corner() const
{
    return qBound(0, m_settings.value(u"Notifications/Corner"_s, 1).toInt(), 3);
}

void Config::setCorner(int value)
{
    setValue(u"Notifications/Corner"_s, value);
}

int Config::size() const
{
    return qBound(0, m_settings.value(u"Notifications/Size"_s, 1).toInt(), 2);
}

void Config::setSize(int value)
{
    setValue(u"Notifications/Size"_s, value);
}

int Config::seconds() const
{
    return qBound(0, m_settings.value(u"Notifications/Seconds"_s, 0).toInt(), 60);
}

void Config::setSeconds(int value)
{
    setValue(u"Notifications/Seconds"_s, value);
}

bool Config::bigscreenSession() const
{
    return qEnvironmentVariable("PLASMA_PLATFORM").contains(u"mediacenter"_s);
}
