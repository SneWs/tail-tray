#include "QmlAccountAdapter.h"

#include "../MainWindow.h"
#include "../TailRunner.h"
#include "../TailSettings.h"

#include <QDateTime>
#include <QDesktopServices>
#include <QInputDialog>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QUrl>

namespace {
    constexpr int kProfilePicSize = 92;
}

QmlAccountAdapter::QmlAccountAdapter(TailRunner* runner, TailSettings& settings, QObject* parent)
    : QObject(parent)
    , pTailRunner(runner)
    , pNetworkManager(std::make_unique<QNetworkAccessManager>(this))
    , pSettings(settings) { }

QString QmlAccountAdapter::adminConsoleUrl() const {
    return pSettings.adminConsoleUrl();
}

bool QmlAccountAdapter::multipleAccounts() const {
    return accounts.count() > 1;
}

void QmlAccountAdapter::setSelectedAccountId(const QString& accountId) {
    if (m_selectedAccountId == accountId)
        return;

    m_selectedAccountId = accountId;

    TailAccountInfo account{};
    for (const auto& acc : accounts) {
        if (acc.id == accountId) {
            account = acc;
            break;
        }
    }

    const bool isActive = !accountId.isEmpty() && account.account.endsWith(QLatin1Char('*'));
    m_selectedAccountIsActive = isActive;

    if (isActive) {
        // The active account's details come from the daemon status rather than the list entry.
        m_hasAccountDetails = true;
        showAccountDetails(true);

        emit selectionChanged();
        return;
    }

    if (accountId.isEmpty()) {
        // Nothing selected, so back to the placeholder text like the widget UI did.
        m_hasAccountDetails = false;
        showAccountDetails(false);

        emit selectionChanged();
        return;
    }

    // Nth account that isn't active: show what the list knows about it.
    m_hasAccountDetails = true;

    m_displayName = account.account;
    m_loginName = account.tailnet;
    m_email = account.account;
    m_backendState = tr("Not running");
    m_keyExpiry.clear();

    m_profilePic = QPixmap{};
    m_profilePicUrl.clear();

    emit statusChanged();
    emit selectionChanged();
}

void QmlAccountAdapter::onAccountsListed(const QList<TailAccountInfo>& foundAccounts) {
    accounts = foundAccounts;

    // The list is rebuilt, so any selection goes with it.
    m_selectedAccountId.clear();
    m_selectedAccountIsActive = false;

    accountsListModel.setAccounts(foundAccounts);

    emit accountsChanged();
    emit selectionChanged();
}

void QmlAccountAdapter::onTailStatusChanged(const TailStatus& status) {
    pTailStatus = status;

    showAccountDetails(false);

    if (pTailStatus.user.id <= 0) {
        // Not logged in, so there are no details to show.
        return;
    }

    // Show the account details view for whoever is logged in.
    m_displayName = pTailStatus.user.displayName;
    m_loginName = pTailStatus.user.loginName;
    m_email = pTailStatus.user.loginName;
    m_backendState = pTailStatus.backendState;

    // Show the key expiry date in a more human-readable format. A null KeyExpiry from the daemon
    // means the key never expires, so say that instead of computing a bogus relative time from an
    // invalid date.
    if (!pTailStatus.self.keyExpiry.isValid()) {
        m_keyExpiry = tr("Never");
    }
    else {
        const auto now = QDateTime::currentDateTime();
        const auto daysToExpiry = now.daysTo(pTailStatus.self.keyExpiry);

        const auto monthsToExpiry = daysToExpiry / 30;
        if (monthsToExpiry > 0) {
            m_keyExpiry = tr("in %1 months").arg(monthsToExpiry);
        }
        else if (daysToExpiry < 1) {
            m_keyExpiry = tr("in less then 1 day");
        }
        else {
            m_keyExpiry = tr("in %1 days").arg(daysToExpiry);
        }
    }

    showAccountDetails(true);
}

void QmlAccountAdapter::addAccount() {
    pTailRunner->login();
}

void QmlAccountAdapter::loginWithCustomUrl(const QString& url, const QString& adminUrl) {
    if (url.isEmpty())
        return;

    // Save the admin console URL, deriving it from the control server when left empty — exactly
    // what CustomControlServerDlg::adminConsoleUrl() did in the widget UI.
    QString resolvedAdminUrl = adminUrl;
    if (resolvedAdminUrl.isEmpty())
        resolvedAdminUrl = url + QStringLiteral("/admin");

    pSettings.adminConsoleUrl(resolvedAdminUrl);
    emit statusChanged();

    pTailRunner->login(url);
}

void QmlAccountAdapter::logout() {
    // The active account is the one marked with '*'; any other is where to go next.
    QString nextAccountId;
    for (const auto& acc : accounts) {
        if (!acc.account.endsWith(QLatin1Char('*'))) {
            nextAccountId = acc.id;
            break;
        }
    }

    pTailRunner->logout(nextAccountId);

    // The account that was logged out is gone from the list once the daemon re-reads it, but
    // drop the selection now so the UI does not keep showing its details.
    const auto loggedOutAccountId = m_selectedAccountId;
    if (!loggedOutAccountId.isEmpty()) {
        for (int i = 0; i < accounts.count(); ++i) {
            if (accounts.at(i).id == loggedOutAccountId) {
                accounts.removeAt(i);
                break;
            }
        }

        accountsListModel.setAccounts(accounts);
        emit accountsChanged();
    }

    m_selectedAccountId.clear();
    showAccountDetails(false);

    emit selectionChanged();
    emit statusChanged();

    if (auto* wnd = qobject_cast<MainWindow*>(parent()))
        wnd->userLoggedOut();
}

void QmlAccountAdapter::switchToAccount(const QString& accountId) {
    if (accountId.isEmpty())
        return;

    pTailRunner->switchAccount(accountId);
}

void QmlAccountAdapter::openAdminConsole() {
    // Fall back to the stock console when no custom one was saved, as the widget UI did.
    QString url = pSettings.adminConsoleUrl();
    if (url.isEmpty())
        url = QStringLiteral("https://login.tailscale.com/admin");

    QDesktopServices::openUrl(QUrl(url));
}

void QmlAccountAdapter::showAccountDetails(bool show) {
    m_hasAccountDetails = false;

    if (!show) {
        // Back to the placeholder the widget UI showed when nothing was selected.
        m_displayName = tr("Select an account in the list to view details");
        m_loginName.clear();
        m_email.clear();
        m_backendState.clear();
        m_keyExpiry.clear();

        m_profilePic = QPixmap{};
        m_profilePicUrl.clear();

        emit statusChanged();
        return;
    }

    m_hasAccountDetails = true;

    // Load the profile picture if there is a URL for it.
    m_profilePicUrl = pTailStatus.user.profilePicUrl;

    loadProfilePic(pTailStatus.user.profilePicUrl);

    emit statusChanged();
}

void QmlAccountAdapter::loadProfilePic(const QString& url) {
    if (url.isEmpty()) {
        // Cache the empty pixmap for the empty URL so it is not fetched again.
        profilePicCache.insert(url, QPixmap{});
        m_profilePic = QPixmap{};

        return;
    }

    const auto cached = profilePicCache.constFind(url);
    if (cached != profilePicCache.constEnd()) {
        // Use the cached pixmap.
        m_profilePic = cached->scaled(kProfilePicSize, kProfilePicSize, Qt::KeepAspectRatio,
                                      Qt::SmoothTransformation);

        return;
    }

    QNetworkReply* reply = pNetworkManager->get(QNetworkRequest(QUrl(url)));
    pActiveProfilePicReply = reply;

    connect(reply, &QNetworkReply::finished, this, [this, reply, url]() {
        if (reply->error() == QNetworkReply::NoError) {
            QPixmap pixmap;
            if (pixmap.loadFromData(reply->readAll())) {
                profilePicCache.insert(url, pixmap); // Cache the pixmap

                if (reply == pActiveProfilePicReply) {
                    m_profilePic = pixmap.scaled(kProfilePicSize, kProfilePicSize,
                                                 Qt::KeepAspectRatio, Qt::SmoothTransformation);

                    emit statusChanged();
                }
            }
        }

        reply->deleteLater();
    });
}
