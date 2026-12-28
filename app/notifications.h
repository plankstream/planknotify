// SPDX-FileCopyrightText: 2026 PlankNotify contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QAbstractListModel>
#include <QHash>
#include <QImage>
#include <QQmlEngine>
#include <QQuickImageProvider>
#include <QTimer>

class Config;

// The notification service every program sends to, org.freedesktop.Notifications on the session bus
// (the Desktop Notifications Specification, 1.2), and the notifications showing now, newest first, for
// the cards. Plasma's desktop has its own; Plasma Bigscreen has none, which is where this one runs.
//
// Each goes away by itself. Actions aren't offered, as the remote can't reach the cards.
class Notifications : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Role {
        IdRole = Qt::UserRole + 1,
        AppNameRole,
        SummaryRole,
        BodyRole,
        IconRole,
        CriticalRole,
        TimeoutRole,
        // Changes each time a notification is replaced, so its countdown starts again
        SerialRole,
    };
    Q_ENUM(Role)

    static Notifications *instance();
    static Notifications *create(QQmlEngine *, QJSEngine *);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // Takes the service's name, in the background part; false when something else has it
    Q_INVOKABLE bool listen();
    // A picture sent with a notification, for the cards
    QImage image(uint id) const;

    // The specification's methods, through NotificationsBus
    QStringList capabilities() const;
    uint notify(const QString &appName, uint replacesId, const QString &appIcon, const QString &summary, const QString &body, const QVariantMap &hints,
                int expireTimeout);
    void closeNotification(uint id);

Q_SIGNALS:
    void closed(uint id, uint reason);
    void countChanged();

private:
    explicit Notifications(QObject *parent = nullptr);

    struct Notification {
        uint id = 0;
        QString appName;
        QString summary;
        QString body;
        QString icon;
        bool critical = false;
        int timeout = 0;
        int serial = 0;
        QTimer *timer = nullptr;
    };

    int rowOf(uint id) const;
    void close(uint id, uint reason);
    int timeoutFor(const Notification &notification, int asked) const;

    QList<Notification> m_shown;
    QHash<uint, QImage> m_images;
    uint m_nextId = 1;
    int m_nextSerial = 1;
    Config *m_config = nullptr;
};

// The service's D-Bus face, at /org/freedesktop/Notifications: the specification's methods and signals,
// passed on to Notifications
class NotificationsBus : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.Notifications")

public:
    explicit NotificationsBus(Notifications *notifications);

public Q_SLOTS:
    Q_SCRIPTABLE QStringList GetCapabilities() const;
    Q_SCRIPTABLE uint Notify(const QString &appName, uint replacesId, const QString &appIcon, const QString &summary, const QString &body,
                             const QStringList &actions, const QVariantMap &hints, int expireTimeout);
    Q_SCRIPTABLE void CloseNotification(uint id);
    Q_SCRIPTABLE QString GetServerInformation(QString &vendor, QString &version, QString &specVersion) const;

Q_SIGNALS:
    Q_SCRIPTABLE void NotificationClosed(uint id, uint reason);
    Q_SCRIPTABLE void ActionInvoked(uint id, const QString &actionKey);

private:
    Notifications *m_notifications;
};

// Serves the pictures sent with notifications to the cards, as image://planknotify/<id>
class NotificationImages : public QQuickImageProvider
{
public:
    NotificationImages();
    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;
};

// For the settings: which program shows notifications, a test one, and starting the background part
class Service : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // "planknotify", another program's name, or "" when nothing shows them
    Q_PROPERTY(QString owner READ owner NOTIFY ownerChanged)

public:
    explicit Service(QObject *parent = nullptr);

    QString owner() const;

    Q_INVOKABLE void sendTest();
    Q_INVOKABLE void startBackground();

Q_SIGNALS:
    void ownerChanged();

private:
    void update();

    QString m_owner;
};
