#include "CustomControlServerDlg.h"
#include "ui_CustomControlServerDlg.h"

CustomControlServerDlg::CustomControlServerDlg(QWidget* parent)
    : QDialog(parent)
    , ui(new Ui::CustomControlServerDlg)
{
    ui->setupUi(this);
}

CustomControlServerDlg::~CustomControlServerDlg()
{
    delete ui;
}

QString CustomControlServerDlg::controlServerUrl() const {
    return ui->txtControlServerUrl->text().trimmed();
}

QString CustomControlServerDlg::adminConsoleUrl() const {
    QString adminUrl = ui->txtAdminConsoleUrl->text().trimmed();

    // If empty, construct default from control server URL
    if (adminUrl.isEmpty()) {
        QString controlUrl = ui->txtControlServerUrl->text().trimmed();
        if (!controlUrl.isEmpty()) {
            adminUrl = controlUrl + "/admin";
        }
    }

    return adminUrl;
}

void CustomControlServerDlg::setControlServerUrl(const QString& url) {
    ui->txtControlServerUrl->setText(url);
}

void CustomControlServerDlg::setAdminConsoleUrl(const QString& url) {
    ui->txtAdminConsoleUrl->setText(url);
}
