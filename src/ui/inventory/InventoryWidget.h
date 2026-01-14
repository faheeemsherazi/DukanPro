#ifndef INVENTORYWIDGET_H
#define INVENTORYWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QLineEdit>
#include <QPushButton>

class InventoryWidget : public QWidget {
    Q_OBJECT

public:
    explicit InventoryWidget(QWidget *parent = nullptr);
    void refresh();

private slots:
    void onAddProduct();
    void onEditProduct();
    void onDeleteProduct();
    void onSearchProduct(const QString &text);

private:
    QTableWidget *m_table;
    QLineEdit *m_searchBar;

    QPushButton *m_btnAdd;
    QPushButton *m_btnEdit;
    QPushButton *m_btnDelete;

    void setupUI();
    void checkAndFixDatabase(); // <--- This will fix the missing columns
    void loadInventory(const QString &filter = "");
};

#endif // INVENTORYWIDGET_H