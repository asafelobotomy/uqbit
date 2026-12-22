#include "notify.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QVariantMap>

namespace uqbit {

// Whether the notification service reads the body as markup: then a torrent's name is escaped,
// so "<b>" in it shows as written and an <img> in it is never fetched.
static bool bodyIsMarkup()
{
    const QDBusMessage ask = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.Notifications"), QStringLiteral("/org/freedesktop/Notifications"),
        QStringLiteral("org.freedesktop.Notifications"), QStringLiteral("GetCapabilities"));
    const QDBusMessage r = QDBusConnection::sessionBus().call(ask, QDBus::Block, 3000);
    return r.type() == QDBusMessage::ReplyMessage && !r.arguments().isEmpty()
           && r.arguments().constFirst().toStringList().contains(QLatin1String("body-markup"));
}

QString notificationBody(const QString &text, bool markup)
{
    return markup ? text.toHtmlEscaped() : text;
}

static void send(const QString &summary, const QString &plainBody, QVariantMap hints, int timeout)
{
    const QString body = notificationBody(plainBody, bodyIsMarkup());
    QDBusMessage m = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.Notifications"), QStringLiteral("/org/freedesktop/Notifications"),
        QStringLiteral("org.freedesktop.Notifications"), QStringLiteral("Notify"));
    hints.insert("desktop-entry", QStringLiteral("io.github.asafelobotomy.uqbit"));
    m << QStringLiteral("uQbit") << quint32(0) << QStringLiteral("io.github.asafelobotomy.uqbit")
      << summary << body << QStringList() << hints << qint32(timeout);
    QDBusConnection::sessionBus().call(m, QDBus::Block, 3000);
}

void notifyFinished(const QString &name, const QString &path)
{
    send(QStringLiteral("Download finished"), path.isEmpty() ? name : name + "\n" + path,
         {{"category", QStringLiteral("transfer.complete")}}, -1);
}

void notifyThreat(const QString &name, const QString &what)
{
    // urgency 2 = critical; 0 = it stays until dismissed.
    send(QStringLiteral("Threat found in a download"), name + "\n" + what,
         {{"category", QStringLiteral("transfer.error")}, {"urgency", QVariant::fromValue(uchar(2))}}, 0);
}

} // namespace uqbit
