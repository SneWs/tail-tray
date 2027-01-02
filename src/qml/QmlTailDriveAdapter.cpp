#include "QmlTailDriveAdapter.h"

#if defined(DAVFS_ENABLED)

#include "../KnownValues.h"
#include "../ManageDriveWindow.h"
#include "../TailRunner.h"

#include <QDir>
#include <QFile>
#include <QMessageBox>

namespace {
    /// The davfs2 secrets entry the tail drive needs, as written by fixDavFsSetup().
    const QString kDavFsSecretsEntry = KnownValues::tailDavFsUrl + QStringLiteral("\tGuest\tGuest\n");
}

QmlTailDriveAdapter::QmlTailDriveAdapter(TailRunner* runner, QObject* parent)
    : QObject(parent)
    , pTailRunner(runner) { }

bool QmlTailDriveAdapter::isTailDriveFileAlreadySetup() {
#if defined(WINDOWS_BUILD)
    return true;
#endif

    auto homeDavFsSecret = KnownValues::getTailDriveFilePath();

    // Create the .davfs2 folder if it doesn't exist
    QFile davFsSecret(homeDavFsSecret);
    if (!davFsSecret.open(QIODevice::ReadWrite)) {
        davFsSecret.close();
        return false;
    }

    auto fileContent = QString(davFsSecret.readAll());
    auto lines = fileContent.split('\n', Qt::SkipEmptyParts);
    for (const auto& line : lines) {
        if (line.trimmed().startsWith('#'))
            continue; // Comment
        if (line.contains(KnownValues::tailDavFsUrl, Qt::CaseInsensitive)) {
            return true;
        }
    }

    return false;
}

void QmlTailDriveAdapter::stateChangedTo(const TailStatus& tailStatus) {
    pTailStatus = tailStatus;

    const auto wasNeeded = m_davFsSetupNeeded;
    m_davFsSetupNeeded = !isTailDriveFileAlreadySetup();
    if (wasNeeded != m_davFsSetupNeeded)
        emit davFsChanged();

    tailDrivesToUi();
}

void QmlTailDriveAdapter::drivesConfiguredChanged(bool configured) {
    pTailStatus.drivesConfigured = configured;

    if (!configured)
        emit drivesChanged();
}

void QmlTailDriveAdapter::addDrive() {
    ManageDriveWindow dlg(TailDriveInfo{}, nullptr);

    const auto result = dlg.exec();
    if (result != QDialog::Accepted)
        return;

    const auto newDrive = dlg.driveInfo();
    pTailStatus.drives.push_back(newDrive);

    pTailRunner->addDrive(newDrive);

    tailDrivesToUi();
}

void QmlTailDriveAdapter::removeDrive(int driveIndex) {
    if (driveIndex < 0 || driveIndex >= pTailStatus.drives.count())
        return;

    const auto& drive = pTailStatus.drives.at(driveIndex);

    const auto answer = QMessageBox::question(
        nullptr, tr("Are you sure?"),
        tr("Do you really want to remove the share ") + drive.path + QStringLiteral("?"),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes);

    if (answer != QMessageBox::Yes)
        return;

    pTailRunner->removeDrive(drive);

    pTailStatus.drives.removeAt(driveIndex);
    tailDrivesToUi();
}

void QmlTailDriveAdapter::fixDavFsSetup() {
    if (isTailDriveFileAlreadySetup())
        return;

    auto homeDir = KnownValues::getHomeDir();
    auto homeDavFsSecret = KnownValues::getTailDriveFilePath();

    // Create the .davfs2 folder if it doesn't exist
    auto davDir = QDir(homeDir);
    (void)davDir.mkpath(QStringLiteral(".davfs2")); // Don't care for return val

    QFile davFsSecret(homeDavFsSecret);
    if (!davFsSecret.open(QIODevice::ReadWrite))
        return;

    // We need to add our config lines
    davFsSecret.seek(davFsSecret.size());
    davFsSecret.write(QStringLiteral("\n# Tailscale davfs server config\n").toUtf8());
    davFsSecret.write(kDavFsSecretsEntry.toUtf8());

    davFsSecret.close();

    QMessageBox::information(nullptr, QStringLiteral("Tail Tray"),
                             tr("davfs2 config has been written"));

    const auto wasNeeded = m_davFsSetupNeeded;
    m_davFsSetupNeeded = !isTailDriveFileAlreadySetup();
    if (wasNeeded != m_davFsSetupNeeded)
        emit davFsChanged();
}

void QmlTailDriveAdapter::tailDrivesToUi() const {
    // The model is a member, but the method only pushes into it; const_cast keeps the signature
    // matching the other tailDrivesToUi callers.
    const_cast<QmlTailDrivesModel*>(&drivesListModel)->setDrives(pTailStatus.drives);
}

#endif // DAVFS_ENABLED
