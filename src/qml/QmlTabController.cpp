#include "QmlTabController.h"

QmlTabController::QmlTabController(QObject* parent)
    : QObject(parent) { }

void QmlTabController::setCurrentTab(const QString& tab) {
    if (m_currentTab == tab)
        return;

    m_currentTab = tab;

    emit currentTabChanged();
}
