#ifndef POSWIDGET_H
#define POSWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QLineEdit>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>

class PosWidget : public QWidget {
    Q_OBJECT

public:
    explicit PosWidget(QWidget *parent = nullptr);

    // --- NEW: Allow Dashboard to refresh data ---
    void refresh();

private slots:
    void onSearchProduct(const QString &text);
    void onAddToCart();
    void onCheckoutClicked();
    void onSearchReturnPressed();
    void onChangeCustomer();

private:
    QLineEdit *m_searchBar;
    QTableWidget *m_productTable;
    QPushButton *m_btnAddManual;

    QTableWidget *m_cartTable;
    QLabel *m_totalLabel;
    QLabel *m_itemCountLabel;
    QPushButton *m_btnCheckout;

    QWidget *m_customerPanel;
    QLabel *m_customerNameLabel;
    QPushButton *m_btnChangeCustomer;

    int m_currentCustomerId = 0;
    QString m_currentCustomerName = "Walk-in Customer";

    double m_grandTotal = 0.0;

    void setupUI();
    void applyStyles();
    void loadProducts();
    void updateGrandTotal();
    void addProductToBill(int row, int quantity);
};

#endif // POSWIDGET_H