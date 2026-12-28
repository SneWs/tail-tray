#ifndef QMLTAILDRIVEADAPTER_H
#define QMLTAILDRIVEADAPTER_H

#include <QAbstractListModel>
#include <QObject>

#if defined(DAVFS_ENABLED)
#include "../models/Models.h"
#endif

class TailRunner;

#if defined(DAVFS_ENABLED)
/// Role model over the configured tail drives. Kept next to its only consumer so the roles stay
/// in one place.
class QmlTailDrivesModel final : public QAbstractListModel {
    Q_OBJECT
public:
    enum Roles {
        DriveIndexRole = Qt::UserRole + 1,
        NameRole,
        PathRole,
    };

    explicit QmlTailDrivesModel(QObject* parent = nullptr)
        : QAbstractListModel(parent) { }

    void setDrives(const QList<TailDriveInfo>& drives) {
        beginResetModel();
        m_drives = drives;
        endResetModel();

        emit drivesChanged();
    }

    [[nodiscard]] int rowCount(const QModelIndex& parent = QModelIndex()) const override {
        if (parent.isValid())
            return 0;

        return static_cast<int>(m_drives.count());
    }

    [[nodiscard]] QVariant data(const QModelIndex& index, int role) const override {
        if (!index.isValid() || index.row() >= m_drives.count())
            return {};

        const auto& drive = m_drives.at(index.row());

        switch (role) {
            case DriveIndexRole: return index.row();
            case NameRole: return drive.name;
            case PathRole: return drive.path;
            default: return {};
        }
    }

    [[nodiscard]] QHash<int, QByteArray> roleNames() const override {
        return {
            { DriveIndexRole, "driveIndex" },
            { NameRole, "name" },
            { PathRole, "path" },
        };
    }

signals:
    void drivesChanged();

private:
    QList<TailDriveInfo> m_drives;
};
#endif // DAVFS_ENABLED

/// Exposes the tail drive shares and their actions to QML.
///
/// This replaces TailDriveUiManager: the drive table is now a role model and the Add / Remove
/// buttons are invokables. The davfs2 setup check stays here too, since it decides whether the
/// "Fix it for me" button is enabled.
class QmlTailDriveAdapter final : public QObject {
    Q_OBJECT

#if defined(DAVFS_ENABLED)
    /// The configured drives, as a role model so the QML ListView can render it.
    Q_PROPERTY(QAbstractItemModel* drives READ drivesModel CONSTANT)

    /// True when the davfs2 secrets file already has the tail drive entry, which is what decides
    /// whether the "Fix it for me" button is enabled.
    Q_PROPERTY(bool davFsSetupNeeded READ davFsSetupNeeded NOTIFY davFsChanged)
#endif

public:
#if defined(DAVFS_ENABLED)
    explicit QmlTailDriveAdapter(TailRunner* runner, QObject* parent = nullptr);

    [[nodiscard]] QAbstractItemModel* drivesModel() const { return const_cast<QmlTailDrivesModel*>(&drivesListModel); }

    [[nodiscard]] bool davFsSetupNeeded() const { return m_davFsSetupNeeded; }

    /// Called by MainWindow whenever the tail state changes, so the drive list follows the daemon.
    void stateChangedTo(const TailStatus& tailStatus);

    /// Called by MainWindow when the daemon reports a drive listing error.
    void drivesConfiguredChanged(bool configured);

    /// Adds a share through the ManageDriveWindow dialog, as the Add button did.
    Q_INVOKABLE void addDrive();

    /// Removes the share at `driveIndex` after asking, as the Remove button did.
    Q_INVOKABLE void removeDrive(int driveIndex);

    /// Writes the davfs2 secrets entry, as the "Fix it for me" button did.
    Q_INVOKABLE void fixDavFsSetup();

signals:
    void drivesChanged();
    void davFsChanged();

private:
    [[nodiscard]] static bool isTailDriveFileAlreadySetup();

    void tailDrivesToUi() const;

private:
    TailRunner* pTailRunner;
    TailStatus pTailStatus{};

    QmlTailDrivesModel drivesListModel{this};

    bool m_davFsSetupNeeded = false;
#endif // DAVFS_ENABLED
};

#endif // QMLTAILDRIVEADAPTER_H
