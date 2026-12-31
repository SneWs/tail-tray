#ifndef QMLTHEMEADAPTER_H
#define QMLTHEMEADAPTER_H

#include <QObject>
#include <QString>

class ThemeManager;

/// Exposes the current theme to QML so the pages can pick dark or light colours and icons.
///
/// This replaces the widget style sheet that followed the platform theme: QML reads `isDarkMode`
/// and re-evaluates whenever it changes. The override comes from the UI settings page, which
/// writes through QmlSettingsAdapter and then calls setOverride() on the ThemeManager.
class QmlThemeAdapter final : public QObject {
    Q_OBJECT

    /// True when the UI is in dark mode, following the override or the platform.
    Q_PROPERTY(bool isDarkMode READ isDarkMode NOTIFY themeChanged)

    /// The remove-row cross icon for the current theme, as a qrc URL. QML binds an Image's
    /// source to this; the NOTIFY makes it switch with the theme.
    Q_PROPERTY(QString removeIconUrl READ removeIconUrl NOTIFY themeChanged)

public:
    explicit QmlThemeAdapter(ThemeManager& tm, QObject* parent = nullptr);

    [[nodiscard]] bool isDarkMode() const;

    /// The dark/light variant of the remove-row cross, e.g. "qrc:/tray/dark-x".
    [[nodiscard]] QString removeIconUrl() const;


    /// Called by MainWindow when the theme override changes, so the bindings re-evaluate.
    void refresh();

signals:
    void themeChanged();

private:
    ThemeManager& themeManager;
};

#endif // QMLTHEMEADAPTER_H
