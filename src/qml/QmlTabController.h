#ifndef QMLTABCONTROLLER_H
#define QMLTABCONTROLLER_H

#include <QObject>

/// Lets the widget side drive which QML tab is showing, and lets QML tell the widget side when
/// the user closes the window.
///
/// MainWindow used to call tabWidget->setCurrentIndex() from showSettingsTab() and friends, and
/// wired btnSettingsClose to settingsClosed(). Those two jobs are the only cross-boundary tab
/// interaction left, so they live here as a context object instead of leaking QQuickWidget
/// internals into MainWindow.
class QmlTabController final : public QObject {
    Q_OBJECT

    /// The tab currently showing, by name. One of: account, settings, tailDrive, devices,
    /// networkStatus, uiSettings, about.
    Q_PROPERTY(QString currentTab READ currentTab WRITE setCurrentTab NOTIFY currentTabChanged)

public:
    explicit QmlTabController(QObject* parent = nullptr);

    [[nodiscard]] QString currentTab() const { return m_currentTab; }
    void setCurrentTab(const QString& tab);

signals:
    void currentTabChanged();

    /// Emitted when the user presses Close, so MainWindow can sync settings and hide itself.
    void closeRequested();

public slots:
    /// Called from QML when the Close button is pressed. Emits closeRequested().
    void requestClose() { emit closeRequested(); }

private:
    QString m_currentTab;
};

#endif // QMLTABCONTROLLER_H
