// "Check my torrent address" in the window (address.h).
#include "address.h"
#include "app.h"
#include "privacy.h"

#include <QCoreApplication>
#include <QPointer>
#include <QThreadPool>

namespace uqbit {

void App::checkAddress()
{
    if (!m_client || m_status != "ready" || m_address.value("busy").toBool())
        return;
    m_address = {{"busy", true}};
    emit addressChanged();
    // Finding the VPN may ask NetworkManager (a process): off the window's thread.
    QPointer<App> self(this);
    QThreadPool::globalInstance()->start([self] {
        const QString vpn = detectVpn();
        QMetaObject::invokeMethod(QCoreApplication::instance(), [self, vpn] {
            if (!self || !self->m_client)
                return;
            uqbit::checkAddress(self->m_client, self->m_config, vpn, [self](const QJsonObject &v) {
                if (!self)
                    return;
                self->m_address = v.toVariantMap();
                emit self->addressChanged();
            });
        });
    });
}

} // namespace uqbit
