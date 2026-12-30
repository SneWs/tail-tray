#ifndef QMLACCOUNTADAPTER_H
#define QMLACCOUNTADAPTER_H

#include <QAbstractListModel>
#include <QMap>
#include <QObject>
#include <QPixmap>

#include <memory>

#include <QNetworkAccessManager>

#include "../models/Models.h"

QT_BEGIN_NAMESPACE
class QNetworkAccessManager;
class QNetworkReply;
QT_END_NAMESPACE

class TailRunner;
class TailSettings;

/// Role model over the configured accounts. Kept next to its only consumer so the roles and the
/// display rules stay in one place.
class QmlAccountsModel final : public QAbstractListModel {
    Q_OBJECT
public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        TailnetRole,
        LoginNameRole,
        IsActiveRole,
    };

    explicit QmlAccountsModel(QObject* parent = nullptr)
        : QAbstractListModel(parent) { }

    void setAccounts(const QList<TailAccountInfo>& newAccounts) {
        beginResetModel();
        m_accounts = newAccounts;
        endResetModel();

        emit accountsChanged();
    }

    [[nodiscard]] int rowCount(const QModelIndex& parent = QModelIndex()) const override {
        if (parent.isValid())
            return 0;

        return static_cast<int>(m_accounts.count());
    }

    [[nodiscard]] QVariant data(const QModelIndex& index, int role) const override {
        if (!index.isValid() || index.row() >= m_accounts.count())
            return {};

        const auto& account = m_accounts.at(index.row());

        switch (role) {
            case IdRole: return account.id;
            case TailnetRole: return account.tailnet;
            case LoginNameRole: return loginNameOf(account);
            case IsActiveRole: return account.account.endsWith(QLatin1Char('*'));
            default: return {};
        }
    }

    [[nodiscard]] QHash<int, QByteArray> roleNames() const override {
        return {
            { IdRole, "id" },
            { TailnetRole, "tailnet" },
            { LoginNameRole, "loginName" },
            { IsActiveRole, "isActive" },
        };
    }

signals:
    void accountsChanged();

private:
    /// The account line from the daemon carries a trailing '*' for the active one.
    [[nodiscard]] static QString loginNameOf(const TailAccountInfo& account) {
        auto loginName = account.account;
        if (loginName.endsWith(QLatin1Char('*')))
            loginName.chop(1);

        return loginName;
    }

private:
    QList<TailAccountInfo> m_accounts;
};

/// Exposes the account list, the active account's details and the account actions to QML.
///
/// This replaces AccountsTabUiManager: what used to be widget wiring is now a small model plus
/// invokables, and the profile picture loading and caching that lived in the widget UI manager is
/// done here instead.
class QmlAccountAdapter final : public QObject {
    Q_OBJECT

    /// The configured accounts, as a role model so the QML ListView can render it.
    Q_PROPERTY(QAbstractItemModel* accounts READ accountsModel CONSTANT)

    /// The account id of the currently selected row, or an empty string when nothing is selected.
    Q_PROPERTY(QString selectedAccountId READ selectedAccountId WRITE setSelectedAccountId NOTIFY selectionChanged)

    /// True when more than one account is configured, which is what makes the active entry bold.
    Q_PROPERTY(bool multipleAccounts READ multipleAccounts NOTIFY accountsChanged)

    /// True when the active account's details should be shown, ie an account is logged in.
    Q_PROPERTY(bool hasAccountDetails READ hasAccountDetails NOTIFY selectionChanged)

    /// True when the selected account is also the active one. That decides whether the Logout and
    /// Admin console buttons or the Activate account button are shown.
    Q_PROPERTY(bool selectedAccountIsActive READ selectedAccountIsActive NOTIFY selectionChanged)

    /// The active account's details.
    Q_PROPERTY(QString displayName READ displayName NOTIFY statusChanged)
    Q_PROPERTY(QString loginName READ loginName NOTIFY statusChanged)
    Q_PROPERTY(QString email READ email NOTIFY statusChanged)
    Q_PROPERTY(QString backendState READ backendState NOTIFY statusChanged)
    Q_PROPERTY(QString keyExpiry READ keyExpiry NOTIFY statusChanged)

    /// The active account's profile picture, or an empty pixmap when there is none.
    Q_PROPERTY(QPixmap profilePic READ profilePic NOTIFY statusChanged)

    /// The URL the active account's profile picture was fetched from, empty when there is none.
    /// QML loads this straight into an Image; the pixmap above stays for callers that want the
    /// cached, scaled bitmap.
    Q_PROPERTY(QString profilePicUrl READ profilePicUrl NOTIFY statusChanged)

    /// The tailnet admin console URL saved with the custom control server, empty when never set.
    /// The Add account dialog pre-fills its Admin Console URL field from this.
    Q_PROPERTY(QString adminConsoleUrl READ adminConsoleUrl NOTIFY statusChanged)

public:
    explicit QmlAccountAdapter(TailRunner* runner, TailSettings& settings, QObject* parent = nullptr);

    [[nodiscard]] QAbstractItemModel* accountsModel() const { return const_cast<QmlAccountsModel*>(&accountsListModel); }

    [[nodiscard]] QString selectedAccountId() const { return m_selectedAccountId; }
    void setSelectedAccountId(const QString& accountId);

    [[nodiscard]] bool hasAccountDetails() const { return m_hasAccountDetails; }
    [[nodiscard]] bool selectedAccountIsActive() const { return m_selectedAccountIsActive; }

    [[nodiscard]] bool multipleAccounts() const;

    [[nodiscard]] QString displayName() const { return m_displayName; }
    [[nodiscard]] QString loginName() const { return m_loginName; }
    [[nodiscard]] QString email() const { return m_email; }
    [[nodiscard]] QString backendState() const { return m_backendState; }
    [[nodiscard]] QString keyExpiry() const { return m_keyExpiry; }

    [[nodiscard]] QPixmap profilePic() const { return m_profilePic; }

    [[nodiscard]] QString profilePicUrl() const { return m_profilePicUrl; }

    [[nodiscard]] QString adminConsoleUrl() const;

    /// Called by MainWindow when the daemon reports its account list.
    void onAccountsListed(const QList<TailAccountInfo>& foundAccounts);

    /// Called by MainWindow whenever the tail status changes, so the details follow the daemon.
    void onTailStatusChanged(const TailStatus& status);

    /// Account actions, invoked from the QML buttons.
    Q_INVOKABLE void addAccount();

    /// Like addAccount() but pointed at a custom control server. An empty `adminUrl` derives the
    /// admin console from the control server, as the widget dialog did.
    Q_INVOKABLE void loginWithCustomUrl(const QString& url, const QString& adminUrl);

    /// Logs out and switches to the next non-active account, as the widget UI did.
    Q_INVOKABLE void logout();

    /// Makes the given account the active one.
    Q_INVOKABLE void switchToAccount(const QString& accountId);

    /// Opens the tailnet admin console in a browser.
    Q_INVOKABLE void openAdminConsole();

signals:
    void accountsChanged();
    void selectionChanged();
    void statusChanged();

private:
    /// Fills in the detail properties from pTailStatus, or clears them when `show` is false.
    void showAccountDetails(bool show);

    /// Fetches and caches the profile picture for `url`, emitting statusChanged when it lands.
    void loadProfilePic(const QString& url);

private:
    TailRunner* pTailRunner;
    QList<TailAccountInfo> accounts;
    TailStatus pTailStatus{};

    QmlAccountsModel accountsListModel{this};

    QString m_selectedAccountId{};
    bool m_hasAccountDetails = false;
    bool m_selectedAccountIsActive = false;

    QString m_displayName{};
    QString m_loginName{};
    QString m_email{};
    QString m_backendState{};
    QString m_keyExpiry{};

    QPixmap m_profilePic{};
    QString m_profilePicUrl{};

    TailSettings& pSettings;
    std::unique_ptr<QNetworkAccessManager> pNetworkManager;

    /// Keyed on the profile picture URL so re-selecting an account does not fetch again. An empty
    /// URL is cached as an empty pixmap, matching the widget behaviour of not re-fetching.
    QMap<QString, QPixmap> profilePicCache;

    /// The reply currently in flight, so a slow fetch for an account the user already left behind
    /// does not paint over the newer selection.
    QNetworkReply* pActiveProfilePicReply = nullptr;
};

#endif // QMLACCOUNTADAPTER_H
