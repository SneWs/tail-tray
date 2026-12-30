#ifndef THEME_MANAGER_H
#define THEME_MANAGER_H

#include <QIcon>
#include <QObject>

class ThemeManager : public QObject {
    Q_OBJECT

public:
  explicit ThemeManager(QObject* parent = nullptr);
  ~ThemeManager() override;

  bool isDarkMode() const;
  QIcon getConnectedTrayIcon() const;
  QIcon getDisconnectedTrayIcon() const;

  void setOverride(const QString& theme);

  /// Re-reads the platform's dark/light preference (used when the style changes,
  /// e.g. a desktop theme switch while "Follow System" is active).
  void refreshPlatformTheme();

Q_SIGNALS:
  /// Emitted whenever the resolved dark/light state may have changed — either because an
  /// override was set or because the platform theme was re-read. QML listens on this via
  /// QmlThemeAdapter so the colour bindings re-evaluate.
  void themeChanged();

private:
  /// Detects the desktop's dark/light preference on Qt < 6.5, where QStyleHints has no
  /// colorScheme(). Cached after the first query; refreshPlatformTheme() invalidates it.
  bool detectPlatformDarkMode() const;

  QString themeOverride;
  mutable QIcon darkOnIcon;
  mutable QIcon lightOnIcon;
  mutable QIcon darkOffIcon;
  mutable QIcon lightOffIcon;

  mutable bool platformDarkModeCached{false};
  mutable bool platformDarkModeValue{false};
};

#endif
