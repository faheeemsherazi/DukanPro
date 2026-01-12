#include "InventoryWidget.h"
#include "AddProductDialog.h"
#include "../../db/DatabaseManager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QSqlQuery>
#include <QSqlError>

InventoryWidget::InventoryWidget(QWidget *parent) : QWidget(parent) {
    setupUI();
    loadProducts();
    applyStyles();
}

void InventoryWidget::refresh() {
    loadProducts();
}

void InventoryWidget::setupUI() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(15);

    // Header
    QHBoxLayout *headerLayout = new QHBoxLayout();
    QLabel *title = new QLabel("📦 Inventory Management", this);
    title->setObjectName("pageTitle");

    QPushButton *btnAdd = new QPushButton("+ Add New Product", this);
    btnAdd->setObjectName("btnAdd");
    btnAdd->setCursor(Qt::PointingHandCursor);

    // This connects the button to the function below
    connect(btnAdd, &QPushButton::clicked, this, &InventoryWidget::onAddProduct);

    headerLayout->addWidget(title);
    headerLayout->addStretch();
    headerLayout->addWidget(btnAdd);

    // Table
    m_table = new QTableWidget(this);
    m_table->setColumnCount(5);
    m_table->setHorizontalHeaderLabels({"Barcode", "Name", "Cost Price", "Sell Price", "Stock"});
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->verticalHeader()->setVisible(false);
    m_table->setAlternatingRowColors(true);

    mainLayout->addLayout(headerLayout);
    mainLayout->addWidget(m_table);
}

void InventoryWidget::loadProducts() {
    m_table->setRowCount(0);
    QSqlQuery query("SELECT barcode, name, cost_price, sell_price, stock_qty FROM products");
    int row = 0;
    while(query.next()) {
        m_table->insertRow(row);
        m_table->setItem(row, 0, new QTableWidgetItem(query.value(0).toString()));
        m_table->setItem(row, 1, new QTableWidgetItem(query.value(1).toString()));
        m_table->setItem(row, 2, new QTableWidgetItem("Rs. " + query.value(2).toString()));
        m_table->setItem(row, 3, new QTableWidgetItem("Rs. " + query.value(3).toString()));

        int stock = query.value(4).toInt();
        QTableWidgetItem *itemStock = new QTableWidgetItem(QString::number(stock));
        if (stock < 10) {
            itemStock->setForeground(QColor("#e67e22"));
            itemStock->setFont(QFont("Arial", 10, QFont::Bold));
        }
        m_table->setItem(row, 4, itemStock);
        row++;
    }
}

// --- THIS WAS MISSING AND CAUSED THE ERROR ---
void InventoryWidget::onAddProduct() {
    AddProductDialog dlg(this);
    if (dlg.exec() == QDialog::Accepted) {
        loadProducts();
    }
}

void InventoryWidget::applyStyles() {
    this->setStyleSheet(
        "InventoryWidget { background-color: #ecf0f1; }"
        "QLabel#pageTitle { font-size: 24px; font-weight: bold; color: #2c3e50; }"
        "QPushButton#btnAdd { background-color: #27ae60; color: white; padding: 10px 15px; border-radius: 5px; font-weight: bold; border: none; }"
        "QPushButton#btnAdd:hover { background-color: #2ecc71; }"
        "QTableWidget { background-color: white; alternate-background-color: #f9f9f9; color: black; border: 1px solid #bdc3c7; }"
        "QTableWidget::item { padding: 8px; border-bottom: 1px solid #ecf0f1; color: black; }"
        "QHeaderView::section { background-color: #34495e; color: white; padding: 8px; border: none; font-weight: bold; }"
    );
}