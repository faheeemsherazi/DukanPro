#ifndef INVENTORYWIDGET_H
#define INVENTORYWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QLineEdit>

class InventoryWidget : public QWidget {
    Q_OBJECT

public:
    explicit InventoryWidget(QWidget *parent = nullptr);
    void refresh(); // <--- REQUIRED

private slots:
    void onAddProduct();

private:
    QTableWidget *m_table;
    QLineEdit *m_searchBar;

    void setupUI();
    void loadProducts();
    void applyStyles();
};

#endif // INVENTORYWIDGET_H