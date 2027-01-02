#ifndef QMLNETWORKSTATUSADAPTER_H
#define QMLNETWORKSTATUSADAPTER_H

#include <QAbstractListModel>
#include <QObject>

/// Role model over the `tailscale netcheck` report. Kept next to its only consumer so the roles
/// stay in one place.
class QmlNetworkStatusModel final : public QAbstractListModel {
    Q_OBJECT
public:
    enum Roles {
        PropertyRole = Qt::UserRole + 1,
        ValueRole,
        IsHeaderRole,
    };

    explicit QmlNetworkStatusModel(QObject* parent = nullptr)
        : QAbstractListModel(parent) { }

    /// Replaces the report with `results` and `latencies`. The latencies are sorted lowest first
    /// and appended under a header row, as the widget UI did.
    void setReport(const QMap<QString, QString>& results, const QList<QPair<QString, float>>& latencies) {
        beginResetModel();

        m_rows.clear();

        // For the latencies we want to sort on lowest latency first.
        auto sortedLatencies = latencies;
        std::sort(sortedLatencies.begin(), sortedLatencies.end(),
                  [](const QPair<QString, float>& a, const QPair<QString, float>& b) {
                      return a.second < b.second;
                  });

        for (auto it = results.constBegin(); it != results.constEnd(); ++it) {
            Row row;
            row.property = it.key();
            row.value = it.value();

            if (row.property == QLatin1String("Nearest DERP")) {
                // Append the matching latency, as the widget UI did.
                for (const auto& derp : sortedLatencies) {
                    if (derp.first == row.value) {
                        row.value = row.value + QStringLiteral(" (%1ms)").arg(derp.second);
                        break;
                    }
                }
            }

            m_rows.push_back(row);
        }

        Row header;
        header.property = QStringLiteral("DERP Latencies");
        header.isHeader = true;
        m_rows.push_back(header);

        for (const auto& derp : sortedLatencies) {
            Row row;
            row.property = derp.first;

            // Anything at or above a million ms is the "unreachable" marker.
            if (derp.second >= 999999) {
                row.value = QStringLiteral("-");
            }
            else {
                row.value = QString::number(derp.second) + QStringLiteral("ms");
            }

            m_rows.push_back(row);
        }

        endResetModel();

        emit reportChanged();
    }

    [[nodiscard]] int rowCount(const QModelIndex& parent = QModelIndex()) const override {
        if (parent.isValid())
            return 0;

        return static_cast<int>(m_rows.count());
    }

    [[nodiscard]] QVariant data(const QModelIndex& index, int role) const override {
        if (!index.isValid() || index.row() >= m_rows.count())
            return {};

        const auto& row = m_rows.at(index.row());

        switch (role) {
            case PropertyRole: return row.property;
            case ValueRole: return row.value;
            case IsHeaderRole: return row.isHeader;
            default: return {};
        }
    }

    [[nodiscard]] QHash<int, QByteArray> roleNames() const override {
        return {
            { PropertyRole, "propertyRole" },
            { ValueRole, "valueRole" },
            { IsHeaderRole, "isHeader" },
        };
    }

signals:
    void reportChanged();

private:
    struct Row {
        QString property{};
        QString value{};
        bool isHeader = false;
    };

private:
    QList<Row> m_rows;
};

/// Exposes the `tailscale netcheck` report to QML.
///
/// This replaces the widget table that MainWindow::netCheckCompleted() filled in: the sorting and
/// the "Nearest DERP" latency annotation now happen here.
class QmlNetworkStatusAdapter final : public QObject {
    Q_OBJECT

    /// The report rows, as a role model so the QML ListView can render it.
    Q_PROPERTY(QAbstractItemModel* report READ reportModel CONSTANT)

public:
    explicit QmlNetworkStatusAdapter(QObject* parent = nullptr);

    [[nodiscard]] QAbstractItemModel* reportModel() const { return const_cast<QmlNetworkStatusModel*>(&reportListModel); }

    /// Called by MainWindow when a netcheck finishes.
    void netCheckCompleted(const QMap<QString, QString>& results,
                           const QList<QPair<QString, float>>& latencies) {
        reportListModel.setReport(results, latencies);
    }

signals:
    void reportChanged();

private:
    QmlNetworkStatusModel reportListModel{this};
};

#endif // QMLNETWORKSTATUSADAPTER_H
