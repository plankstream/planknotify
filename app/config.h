// SPDX-FileCopyrightText: 2026 PlankNotify contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QQmlEngine>
#include <QSettings>

// The choices, in ~/.config/planknotifyrc. Both the settings screen and the part running in the
// background use them; each sees the other's changes, as the file is watched.
class Config : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // Whether notifications show at all; when off, they're taken and dropped, so programs sending them don't wait
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY changed)
    // 0 top left, 1 top right, 2 bottom left, 3 bottom right
    Q_PROPERTY(int corner READ corner WRITE setCorner NOTIFY changed)
    // 0 small, 1 medium, 2 large
    Q_PROPERTY(int size READ size WRITE setSize NOTIFY changed)
    // How long each stays up, in seconds; 0 lets each take what its length and its sender ask for
    Q_PROPERTY(int seconds READ seconds WRITE setSeconds NOTIFY changed)
    // Whether this is Plasma Bigscreen
    Q_PROPERTY(bool bigscreenSession READ bigscreenSession CONSTANT)

public:
    explicit Config(QObject *parent = nullptr);

    bool enabled() const;
    void setEnabled(bool value);
    int corner() const;
    void setCorner(int value);
    int size() const;
    void setSize(int value);
    int seconds() const;
    void setSeconds(int value);
    bool bigscreenSession() const;

Q_SIGNALS:
    void changed();

private:
    void setValue(const QString &key, const QVariant &value);
    void watch();

    QSettings m_settings;
    QFileSystemWatcher m_watcher;
};
