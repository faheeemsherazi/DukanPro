#ifndef POSWIDGET_H
#define POSWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QList>
#include <QTimer>

struct CartItem {
    QString barcode;
    QString name;
    double price;
    int qty;
    double subtotal;
};

class PosWidget : public QWidget {
    Q_OBJECT

public:
    explicit PosWidget(QWidget *parent = nullptr);
    void refresh();
    bool hasCart() const { return !m_cartItems.isEmpty(); }

    signals:
        // --- THIS IS THE NEW SIGNAL ---
        void databaseUpdated();

private slots:
    void onSearchProduct();
    void executeSearch();
    void onAddToBill();
    void onCheckoutClicked();
    void onRemoveItem();
    void onSelectCustomer();

private:
    QLineEdit *m_searchBar;
    QTableWidget *m_productTable;
    QTableWidget *m_cartTable;
    QLabel *m_totalLabel;
    QLabel *m_lblCustomerName;

    QTimer *m_searchTimer;

    QList<CartItem> m_cartItems;
    int m_selectedCustomerId = 0;
    QString m_selectedCustomerName;

    void setupUI();
    void updateProductTable(const QString &filter = "");
    void updateCartTable();
    void calculateTotals();
    void adjust(int delta);
    void park();
    void resume();
    void clearCart();
    QPushButton *checkout;
    QPushButton *held;
};

#endif // POSWIDGET_H