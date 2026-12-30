pragma Singleton
import QtQuick

/// The single source of colours, spacing and radii for every QML page.
///
/// Dark mode follows `themeAdapter.isDarkMode`, so the override combo on the UI settings page and
/// platform theme changes both land here. The 8px grid keeps spacing consistent; the card radius
/// matches the rounded widget look the old UI had.
QtObject {
    readonly property bool isDarkMode: themeAdapter.isDarkMode

    // 8px grid
    readonly property int spacingUnit: 8
    readonly property int spacingHalf: spacingUnit / 2
    readonly property int spacingDouble: spacingUnit * 2
    readonly property int pagePadding: spacingUnit

    // Rounded cards
    readonly property int cardRadius: 12
    readonly property int controlRadius: 6

    // Compact control metrics. The Basic style defaults (40px buttons, 28px
    // checkbox indicators, 50px combos) are sized for touch; this tray window is
    // mouse-driven and dense, so every control shares these numbers instead.
    readonly property int controlHeight: 28
    readonly property int listRowHeight: 32
    readonly property int menuRowHeight: 26

    // Window chrome
    readonly property int tabWidth: 108
    readonly property int tabBarHeight: spacingUnit * 5 + 4 // 44px
    readonly property int closeBarHeight: spacingUnit * 5 + 4 // 44px

    // Palette. Every colour the pages use is resolved here so switching themes never leaves a
    // stale colour behind.
    readonly property color windowBackground: isDarkMode ? "#1b1e24" : "#eff0f1"
    readonly property color cardBackground: isDarkMode ? "#23262e" : "#fcfcfc"
    readonly property color cardBorder: isDarkMode ? "#2f333d" : "#d6d8db"

    readonly property color textPrimary: isDarkMode ? "#eff0f1" : "#232629"
    readonly property color textSecondary: isDarkMode ? "#a1a5ad" : "#5c6169"
    readonly property color textMuted: isDarkMode ? "#7a7f88" : "#7f868e"

    readonly property color accent: isDarkMode ? "#50a1ff" : "#0e6ad6"
    readonly property color accentText: isDarkMode ? "#1b1e24" : "#ffffff"

    readonly property color controlBackground: isDarkMode ? "#2b2f38" : "#eff0f1"
    readonly property color controlBorder: isDarkMode ? "#3a3e49" : "#c8cbd0"
    readonly property color controlText: isDarkMode ? "#eff0f1" : "#232629"
    readonly property color controlHover: isDarkMode ? "#343843" : "#e2e5e9"
    readonly property color controlPressed: isDarkMode ? "#3c414e" : "#d5d8dd"

    readonly property color selectionBackground: isDarkMode ? "#31465f" : "#c9d8ee"

    readonly property color separator: isDarkMode ? "#32363f" : "#dcdee1"

    readonly property color rowAlternating: isDarkMode ? Qt.darker(cardBackground, 1.06) : Qt.lighter(cardBackground, 0.985)

    readonly property color onlineDot: isDarkMode ? "#3ddc84" : "#1f9d57"
    readonly property color offlineDot: isDarkMode ? "#6b7280" : "#9ca3af"

    readonly property color link: isDarkMode ? "#7aa9ff" : "#0e6ad6"

    // Hover / pressed feedback for clickable rows and tab buttons.
    readonly property color rowHover: isDarkMode ? Qt.lighter(cardBackground, 1.25) : Qt.lighter(cardBackground, 0.97)
    readonly property color rowPressed: isDarkMode ? Qt.lighter(cardBackground, 1.4) : Qt.lighter(cardBackground, 0.93)

    // Check indicator (the compact CheckBox draws its own tick).
    readonly property color checkIndicator: isDarkMode ? "#2b2f38" : "#ffffff"
    readonly property color checkIndicatorBorder: isDarkMode ? "#4a4f5c" : "#9aa0a8"
    readonly property color checkMark: isDarkMode ? "#eff0f1" : "#232629"
}
