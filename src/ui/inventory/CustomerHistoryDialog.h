#ifndef CUSTOMERHISTORYDIALOG_H
#define CUSTOMERHISTORYDIALOG_H

#include <QDialog>
#include <QTableWidget>
#include <QLabel>

class CustomerHistoryDialog : public QDialog {
    Q_OBJECT

public:
    // Pass customerID. If ID=0, it shows Walk-in History.
    explicit CustomerHistoryDialog(int customerId, const QString &name, QWidget *parent = nullptr);

private slots:
    void loadSales();
    void onSaleSelected(int row, int col); // When you click a sale, show items

private:
    int m_customerId;
    QString m_customerName;

    QTableWidget *m_salesTable; // List of visits
    QTableWidget *m_itemsTable; // List of items in that visit
    QLabel *m_lblTotalStats;

    void setupUI();
    void applyStyles();
};

#endif // CUSTOMERHISTORYDIALOG_H