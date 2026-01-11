#ifndef POSWIDGET_H
#define POSWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QLineEdit>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>

class PosWidget : public QWidget {
    Q_OBJECT

public:
    explicit PosWidget(QWidget *parent = nullptr);
    void refresh();

private slots:
    void onSearchProduct(const QString &text);
    void onAddToCart();
    void onRemoveCartItem(); // <--- NEW: Remove Button
    void onCheckoutClicked();
    void onSearchReturnPressed();
    void onChangeCustomer();

private:
    QLineEdit *m_searchBar;
    QTableWidget *m_productTable;
    QPushButton *m_btnAddManual;

    QTableWidget *m_cartTable;
    QPushButton *m_btnRemoveItem; // <--- NEW: Remove Button Widget
    QLabel *m_totalLabel;
    QLabel *m_itemCountLabel;
    QPushButton *m_btnCheckout;

    QWidget *m_customerPanel;
    QLabel *m_customerNameLabel;
    QPushButton *m_btnChangeCustomer;

    int m_currentCustomerId = 0;
    QString m_currentCustomerName = "Walk-in Customer";
    double m_currentCustomerDebt = 0.0; // <--- NEW: Track Debt

    double m_grandTotal = 0.0;

    void setupUI();
    void applyStyles();
    void loadProducts();
    void updateGrandTotal();
    void addProductToBill(int row, int quantity);
    void processSale(double cashPaid, const QString& mode); // <--- NEW: Save to DB
};

#endif // POSWIDGET_H