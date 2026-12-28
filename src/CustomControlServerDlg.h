#ifndef CUSTOMCONTROLSERVERDLG_H
#define CUSTOMCONTROLSERVERDLG_H

#include <QDialog>
#include <QString>

namespace Ui {
class CustomControlServerDlg;
}

class CustomControlServerDlg : public QDialog
{
    Q_OBJECT
public:
    explicit CustomControlServerDlg(QWidget* parent = nullptr);
    ~CustomControlServerDlg() override;

    [[nodiscard]] QString controlServerUrl() const;
    [[nodiscard]] QString adminConsoleUrl() const;

    void setControlServerUrl(const QString& url);
    void setAdminConsoleUrl(const QString& url);

private:
    Ui::CustomControlServerDlg* ui;
};

#endif // CUSTOMCONTROLSERVERDLG_H
