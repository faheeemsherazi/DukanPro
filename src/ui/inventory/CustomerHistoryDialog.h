#ifndef CUSTOMERHISTORYDIALOG_H
#define CUSTOMERHISTORYDIALOG_H

#include <QDialog>
#include <QTableWidget>
#include <QLabel>
#include <QDateEdit> // <--- Added for Date Selection

class CustomerHistoryDialog : public QDialog {
    Q_OBJECT

public:
    explicit CustomerHistoryDialog(int customerId, const QString &customerName, QWidget *parent = nullptr);

private slots:
    void loadVisits();         // Refreshed to use dates
    void onVisitSelected();
    void onPrintReport();      // <--- New Print Function

private:
    int m_customerId;
    QString m_customerName;

    // UI Elements
    QDateEdit *m_dateFrom;     // <--- Date Picker From
    QDateEdit *m_dateTo;       // <--- Date Picker To
    QTableWidget *m_visitTable;
    QTableWidget *m_itemsTable;

    void setupUI();
};

#endif // CUSTOMERHISTORYDIALOG_H