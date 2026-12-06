#include "tray.h"

#include "app.h"
#include "torrents.h"

#include <QBuffer>
#include <QCoreApplication>
#include <QEvent>
#include <QFile>
#include <QGuiApplication>
#include <QIcon>
#include <QImageReader>
#include <QPalette>
#include <QPixmap>
#include <QQuickWindow>

namespace uqbit {

static QString rate(double bytes)
{
    if (bytes < 1024)
        return QStringLiteral("%1 B/s").arg(qRound(bytes));
    if (bytes < 1024 * 1024)
        return QStringLiteral("%1 KiB/s").arg(qRound(bytes / 1024));
    return QStringLiteral("%1 MiB/s").arg(bytes / 1048576.0, 0, 'f', 1);
}

// uQbit's own tray mark, a magnet pulling a download in (not the generic down arrow every
// download app has), drawn in the theme's text colour so it reads on a light or a dark bar.
static QIcon trayIcon()
{
    QFile file(QStringLiteral(":/qt/qml/Uqbit/icons/tray.svg"));
    if (!file.open(QIODevice::ReadOnly))
        return QGuiApplication::windowIcon();
    const QByteArray colour = QGuiApplication::palette().color(QPalette::WindowText).name().toLatin1();
    QByteArray svg = file.readAll().replace("#ffffff", colour);
    QIcon icon;
    for (int size : {16, 22, 24, 32, 48, 64}) {
        QBuffer buffer(&svg);
        QImageReader reader(&buffer, "svg");
        reader.setScaledSize(QSize(size, size));
        const QImage image = reader.read();
        if (!image.isNull())
            icon.addPixmap(QPixmap::fromImage(image));
    }
    return icon.isNull() ? QGuiApplication::windowIcon() : icon;
}

bool Tray::wanted(const QVariantMap &s)
{
    return s.value("close_to_tray").toBool() || s.value("minimize_to_tray").toBool()
           || (s.value("start_in_tray").toBool() && s.value("launch_on_login").toBool());
}

Tray::Tray(App *app, QQuickWindow *window, QObject *parent)
    : QObject(parent), m_app(app), m_window(window)
{
    m_icon.setIcon(trayIcon());
    // A new theme (uQ applies one live) changes the text colour: redraw the mark.
    qApp->installEventFilter(this);
    m_icon.setToolTip(QStringLiteral("uQbit"));
    m_show = m_menu.addAction(tr("Show uQbit"), this, &Tray::toggle);
    m_menu.addSeparator();
    m_menu.addAction(tr("Pause all"), this, [this] { m_app->setRunning({QStringLiteral("all")}, false); });
    m_menu.addAction(tr("Resume all"), this, [this] { m_app->setRunning({QStringLiteral("all")}, true); });
    m_menu.addSeparator();
    m_menu.addAction(tr("Quit uQbit"), this, [] { QCoreApplication::quit(); });
    m_icon.setContextMenu(&m_menu);
    connect(&m_icon, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason r) {
        if (r == QSystemTrayIcon::Trigger || r == QSystemTrayIcon::DoubleClick)
            toggle();
    });
    connect(app, &App::settingsChanged, this, &Tray::update);
    if (window)
        connect(window, &QWindow::visibleChanged, this, [this](bool v) {
            m_show->setText(v ? tr("Hide uQbit") : tr("Show uQbit"));
        });
    m_tip.setInterval(3000);
    connect(&m_tip, &QTimer::timeout, this, &Tray::tooltip);
    update();
}

void Tray::update()
{
    const bool on = wanted(m_app->settings()) && QSystemTrayIcon::isSystemTrayAvailable();
    if (on == m_icon.isVisible())
        return;
    m_icon.setVisible(on);
    if (on) {
        tooltip();
        m_tip.start();
    } else {
        m_tip.stop();
        // Nowhere to come back from: never leave the window hidden without an icon.
        if (m_window && !m_window->isVisible())
            m_app->raise();
    }
    m_app->setTrayShown(on);
}

void Tray::tooltip()
{
    const QVariantMap s = m_app->torrents()->server();
    m_icon.setToolTip(tr("uQbit · ↓ %1 · ↑ %2")
                          .arg(rate(s.value("dl_info_speed").toDouble()),
                               rate(s.value("up_info_speed").toDouble())));
}

void Tray::toggle()
{
    if (m_window && m_window->isVisible() && m_window->visibility() != QWindow::Minimized)
        m_window->hide();
    else
        m_app->raise();
}

bool Tray::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == qApp && event->type() == QEvent::ApplicationPaletteChange)
        m_icon.setIcon(trayIcon());
    return QObject::eventFilter(watched, event);
}

} // namespace uqbit
