#ifndef CUSTOMERWIDGET_H
#define CUSTOMERWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QLineEdit>

class CustomerWidget : public QWidget {
    Q_OBJECT

public:
    explicit CustomerWidget(QWidget *parent = nullptr);
    void refresh(); // Public function to reload list

private slots:
    void onAddCustomer();
    void onSearchCustomer(const QString &text);
    void onViewHistory();
    void onReceivePayment(); // <--- NEW FEATURE: Receive Khata Payment

private:
    QTableWidget *m_table;
    QLineEdit *m_searchBar;

    void setupUI();
    void loadCustomers(const QString &filter = "");
};

#endif // CUSTOMERWIDGET_H