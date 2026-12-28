// SPDX-FileCopyrightText: 2026 PlankNotify contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "notifications.h"
#include "config.h"

#include <QCoreApplication>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusServiceWatcher>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QUrl>

#include <KLocalizedString>

using namespace Qt::StringLiterals;

namespace
{
const QString ServiceName = u"org.freedesktop.Notifications"_s;
const QString ServicePath = u"/org/freedesktop/Notifications"_s;

// No more than this many at once; the oldest goes when another comes
constexpr int MostShown = 3;

// The close reasons in the specification
constexpr uint Expired = 1;
constexpr uint ClosedByCall = 3;

// A picture in the specification's raw form: width, height, row stride, alpha, bits per sample, channels, bytes
QImage imageFromHint(const QVariant &value)
{
    if (!value.canConvert<QDBusArgument>()) {
        return {};
    }
    const QDBusArgument argument = value.value<QDBusArgument>();
    int width = 0;
    int height = 0;
    int stride = 0;
    bool alpha = false;
    int bitsPerSample = 0;
    int channels = 0;
    QByteArray bytes;
    argument.beginStructure();
    argument >> width >> height >> stride >> alpha >> bitsPerSample >> channels >> bytes;
    argument.endStructure();
    if (width <= 0 || height <= 0 || bitsPerSample != 8 || (channels != 3 && channels != 4) || stride < width * channels
        || bytes.size() < qsizetype(stride) * (height - 1) + width * channels) {
        return {};
    }
    const QImage::Format format = channels == 4 ? QImage::Format_RGBA8888 : QImage::Format_RGB888;
    // Copied, as the bytes go when the message does
    return QImage(reinterpret_cast<const uchar *>(bytes.constData()), width, height, stride, format).copy();
}

// The icon a program's desktop file names, from the "desktop-entry" hint
QString iconOfDesktopEntry(const QString &entry)
{
    if (entry.isEmpty() || entry.contains(u'/')) {
        return {};
    }
    const QString path = QStandardPaths::locate(QStandardPaths::ApplicationsLocation, entry + u".desktop"_s);
    QFile file(path);
    if (path.isEmpty() || !file.open(QIODevice::ReadOnly)) {
        return {};
    }
    bool inEntry = false;
    while (!file.atEnd()) {
        const QString line = QString::fromUtf8(file.readLine()).trimmed();
        if (line.startsWith(u'[')) {
            inEntry = line == "[Desktop Entry]"_L1;
        } else if (inEntry && line.startsWith("Icon="_L1)) {
            return line.mid(5);
        }
    }
    return {};
}

// An icon as sent: a name, a path, or a file:// address
QString iconSource(const QString &icon)
{
    if (icon.startsWith("file://"_L1)) {
        return icon;
    }
    if (icon.startsWith(u'/')) {
        return QUrl::fromLocalFile(icon).toString();
    }
    return icon;
}

// The specification allows a little markup in the body: b, i, u, a and img. The cards show b, i, u and
// line breaks; links and pictures can't be used from the remote, so only their text stays.
QString cleanBody(QString body)
{
    static const QRegularExpression unwanted(u"<(?!/?(b|i|u|br)\\b)[^>]*>"_s, QRegularExpression::CaseInsensitiveOption);
    body.remove(unwanted);
    body.replace(u'\n', u"<br>"_s);
    return body.trimmed();
}
}

Notifications *Notifications::instance()
{
    static Notifications *notifications = new Notifications(qApp);
    return notifications;
}

Notifications *Notifications::create(QQmlEngine *, QJSEngine *)
{
    Notifications *notifications = instance();
    QJSEngine::setObjectOwnership(notifications, QJSEngine::CppOwnership);
    return notifications;
}

Notifications::Notifications(QObject *parent)
    : QAbstractListModel(parent)
    , m_config(new Config(this))
{
}

bool Notifications::listen()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.registerObject(ServicePath, new NotificationsBus(this), QDBusConnection::ExportScriptableSlots | QDBusConnection::ExportScriptableSignals)) {
        return false;
    }
    const auto reply = bus.interface()->registerService(ServiceName, QDBusConnectionInterface::DontQueueService, QDBusConnectionInterface::DontAllowReplacement);
    if (!reply.isValid() || reply.value() != QDBusConnectionInterface::ServiceRegistered) {
        bus.unregisterObject(ServicePath);
        return false;
    }
    return true;
}

int Notifications::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_shown.size());
}

QVariant Notifications::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_shown.size()) {
        return {};
    }
    const Notification &notification = m_shown.at(index.row());
    switch (role) {
    case IdRole:
        return notification.id;
    case AppNameRole:
        return notification.appName;
    case SummaryRole:
        return notification.summary;
    case BodyRole:
        return notification.body;
    case IconRole:
        return notification.icon;
    case CriticalRole:
        return notification.critical;
    case TimeoutRole:
        return notification.timeout;
    case SerialRole:
        return notification.serial;
    }
    return {};
}

QHash<int, QByteArray> Notifications::roleNames() const
{
    return {
        {IdRole, "notificationId"},
        {AppNameRole, "appName"},
        {SummaryRole, "summary"},
        {BodyRole, "body"},
        {IconRole, "icon"},
        {CriticalRole, "critical"},
        {TimeoutRole, "timeout"},
        {SerialRole, "serial"},
    };
}

QImage Notifications::image(uint id) const
{
    return m_images.value(id);
}

int Notifications::rowOf(uint id) const
{
    for (int row = 0; row < m_shown.size(); ++row) {
        if (m_shown.at(row).id == id) {
            return row;
        }
    }
    return -1;
}

int Notifications::timeoutFor(const Notification &notification, int asked) const
{
    if (m_config->seconds() > 0) {
        return m_config->seconds() * 1000;
    }
    // Long enough to read, from across the room
    const int reading = qBound(6000, 4000 + int(notification.summary.size() + notification.body.size()) * 60, 20000);
    if (asked > 0) {
        return qBound(4000, asked, 30000);
    }
    // 0 asks for it to stay until closed; with nothing to close it from the couch, it stays a good while
    if (asked == 0 || notification.critical) {
        return 30000;
    }
    return reading;
}

QStringList Notifications::capabilities() const
{
    return {u"body"_s, u"body-markup"_s, u"icon-static"_s};
}

uint Notifications::notify(const QString &appName, uint replacesId, const QString &appIcon, const QString &summary, const QString &body,
                           const QVariantMap &hints, int expireTimeout)
{
    const int existing = replacesId > 0 ? rowOf(replacesId) : -1;
    const uint id = existing >= 0 ? replacesId : m_nextId++;
    if (m_nextId == 0) {
        m_nextId = 1;
    }
    // Taken and dropped when turned off, so the program sending it doesn't wait
    if (!m_config->enabled()) {
        if (existing >= 0) {
            close(id, ClosedByCall);
        }
        return id;
    }

    Notification notification;
    notification.id = id;
    notification.appName = appName;
    notification.summary = summary;
    notification.body = cleanBody(body);
    notification.critical = hints.value(u"urgency"_s).toInt() == 2;
    notification.serial = m_nextSerial++;

    // A picture sent with it comes first, then a picture's path, then the program's icon
    QImage image;
    for (const QString &key : {u"image-data"_s, u"image_data"_s, u"icon_data"_s}) {
        if (hints.contains(key)) {
            image = imageFromHint(hints.value(key));
            break;
        }
    }
    if (!image.isNull()) {
        m_images.insert(id, image);
        notification.icon = u"image://planknotify/%1/%2"_s.arg(id).arg(notification.serial);
    } else {
        m_images.remove(id);
        QString path = hints.value(u"image-path"_s, hints.value(u"image_path"_s)).toString();
        if (path.isEmpty()) {
            path = appIcon;
        }
        if (path.isEmpty()) {
            path = iconOfDesktopEntry(hints.value(u"desktop-entry"_s).toString());
        }
        notification.icon = path.isEmpty() ? u"preferences-desktop-notification"_s : iconSource(path);
    }
    notification.timeout = timeoutFor(notification, expireTimeout);

    if (existing >= 0) {
        Notification &shown = m_shown[existing];
        notification.timer = shown.timer;
        shown = notification;
        shown.timer->start(notification.timeout);
        Q_EMIT dataChanged(index(existing), index(existing));
        return id;
    }

    // Newest first
    notification.timer = new QTimer(this);
    notification.timer->setSingleShot(true);
    connect(notification.timer, &QTimer::timeout, this, [this, id] {
        close(id, Expired);
    });
    notification.timer->start(notification.timeout);
    beginInsertRows({}, 0, 0);
    m_shown.prepend(notification);
    endInsertRows();
    Q_EMIT countChanged();

    while (m_shown.size() > MostShown) {
        close(m_shown.last().id, Expired);
    }
    return id;
}

void Notifications::closeNotification(uint id)
{
    close(id, ClosedByCall);
}

void Notifications::close(uint id, uint reason)
{
    const int row = rowOf(id);
    if (row < 0) {
        return;
    }
    beginRemoveRows({}, row, row);
    Notification notification = m_shown.takeAt(row);
    endRemoveRows();
    notification.timer->deleteLater();
    // Kept a moment, for the card fading out
    QTimer::singleShot(2000, this, [this, id] {
        if (rowOf(id) < 0) {
            m_images.remove(id);
        }
    });
    Q_EMIT countChanged();
    Q_EMIT closed(id, reason);
}

NotificationsBus::NotificationsBus(Notifications *notifications)
    : QObject(notifications)
    , m_notifications(notifications)
{
    connect(notifications, &Notifications::closed, this, &NotificationsBus::NotificationClosed);
}

QStringList NotificationsBus::GetCapabilities() const
{
    return m_notifications->capabilities();
}

uint NotificationsBus::Notify(const QString &appName, uint replacesId, const QString &appIcon, const QString &summary, const QString &body,
                              const QStringList &actions, const QVariantMap &hints, int expireTimeout)
{
    // Actions aren't offered, as the remote can't reach the cards
    Q_UNUSED(actions)
    return m_notifications->notify(appName, replacesId, appIcon, summary, body, hints, expireTimeout);
}

void NotificationsBus::CloseNotification(uint id)
{
    m_notifications->closeNotification(id);
}

QString NotificationsBus::GetServerInformation(QString &vendor, QString &version, QString &specVersion) const
{
    vendor = u"plankstream"_s;
    version = QStringLiteral(PROJECT_VERSION);
    specVersion = u"1.2"_s;
    return u"PlankNotify"_s;
}

NotificationImages::NotificationImages()
    : QQuickImageProvider(QQuickImageProvider::Image)
{
}

QImage NotificationImages::requestImage(const QString &id, QSize *size, const QSize &requestedSize)
{
    // <id>/<serial>; the serial only makes a replaced picture load again
    QImage image = Notifications::instance()->image(id.section(u'/', 0, 0).toUInt());
    if (!image.isNull() && requestedSize.isValid()) {
        image = image.scaled(requestedSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    if (size) {
        *size = image.size();
    }
    return image;
}

Service::Service(QObject *parent)
    : QObject(parent)
{
    auto *watcher = new QDBusServiceWatcher(ServiceName, QDBusConnection::sessionBus(), QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, &Service::update);
    update();
}

void Service::update()
{
    QString owner;
    QDBusConnectionInterface *bus = QDBusConnection::sessionBus().interface();
    if (bus && bus->isServiceRegistered(ServiceName)) {
        const uint pid = bus->servicePid(ServiceName);
        QFile comm(u"/proc/%1/comm"_s.arg(pid));
        owner = pid > 0 && comm.open(QIODevice::ReadOnly) ? QString::fromUtf8(comm.readAll()).trimmed() : i18n("another program");
        // This program, under whatever file name; the system keeps only the first 15 characters
        if (owner == QFileInfo(QCoreApplication::applicationFilePath()).fileName().left(15)) {
            owner = u"planknotify"_s;
        }
    }
    if (owner != m_owner) {
        m_owner = owner;
        Q_EMIT ownerChanged();
    }
}

QString Service::owner() const
{
    return m_owner;
}

void Service::sendTest()
{
    QDBusMessage message = QDBusMessage::createMethodCall(ServiceName, ServicePath, ServiceName, u"Notify"_s);
    message << u"PlankNotify"_s << 0u << u"io.github.plankstream.PlankNotify"_s << i18n("This is a notification")
            << i18n("Programs' notifications show here, over whatever is playing, and go away by themselves.") << QStringList() << QVariantMap() << -1;
    QDBusConnection::sessionBus().asyncCall(message);
}

void Service::startBackground()
{
    if (m_owner.isEmpty()) {
        QProcess::startDetached(QCoreApplication::applicationFilePath(), {u"--background"_s});
    }
}
