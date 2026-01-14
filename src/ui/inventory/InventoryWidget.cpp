#include "InventoryWidget.h"
#include "AddProductDialog.h"
#include "../../db/DatabaseManager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>
#include <QDebug>

InventoryWidget::InventoryWidget(QWidget *parent) : QWidget(parent) {
    checkAndFixDatabase(); // <--- Run the Fixer first!
    setupUI();
    loadInventory();
}

// --- DATABASE AUTO-REPAIR ---
void InventoryWidget::checkAndFixDatabase() {
    // 1. Check existing columns
    QSqlQuery checkQ("PRAGMA table_info(products)");
    bool hasBuyPrice = false;
    bool hasSellPrice = false;
    bool hasPrice = false; // Old column name
    bool hasStockQty = false;
    bool hasStock = false; // Old column name
    bool hasBarcode = false;

    while (checkQ.next()) {
        QString col = checkQ.value(1).toString();
        if (col == "buy_price") hasBuyPrice = true;
        if (col == "sell_price") hasSellPrice = true;
        if (col == "price") hasPrice = true;
        if (col == "stock_qty") hasStockQty = true;
        if (col == "stock") hasStock = true;
        if (col == "barcode") hasBarcode = true;
    }

    QSqlQuery fixQ;

    // 2. Fix Missing Columns
    if (!hasBarcode) {
        fixQ.exec("ALTER TABLE products ADD COLUMN barcode TEXT");
    }

    if (!hasBuyPrice) {
        fixQ.exec("ALTER TABLE products ADD COLUMN buy_price REAL DEFAULT 0");
    }

    // Fix: If 'sell_price' is missing but 'price' exists, create 'sell_price' and copy values
    if (!hasSellPrice) {
        fixQ.exec("ALTER TABLE products ADD COLUMN sell_price REAL DEFAULT 0");
        if (hasPrice) {
            fixQ.exec("UPDATE products SET sell_price = price");
        }
    }

    // Fix: If 'stock_qty' is missing but 'stock' exists, create 'stock_qty' and copy values
    if (!hasStockQty) {
        fixQ.exec("ALTER TABLE products ADD COLUMN stock_qty INTEGER DEFAULT 0");
        if (hasStock) {
            fixQ.exec("UPDATE products SET stock_qty = stock");
        }
    }
}

// --- HELPER: SAFE WARNING BOX ---
void showSafeInvWarning(QWidget *parent, QString title, QString text) {
    QMessageBox msg(parent);
    msg.setWindowTitle(title);
    msg.setText(text);
    msg.setIcon(QMessageBox::Warning);
    msg.setStyleSheet(R"(
        QMessageBox { background-color: #f0f3f5; }
        QLabel { color: #2c3e50; min-width: 300px; }
        QPushButton { color: white; background-color: #34495e; padding: 5px 15px; border-radius: 4px; }
        QPushButton:hover { background-color: #2c3e50; }
    )");
    msg.exec();
}

void InventoryWidget::setupUI() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(15);

    // --- TOP BAR ---
    QHBoxLayout *topLayout = new QHBoxLayout;

    m_searchBar = new QLineEdit(this);
    m_searchBar->setPlaceholderText("🔍 Search Product by Name or Barcode...");
    m_searchBar->setFixedHeight(40);
    m_searchBar->setStyleSheet("QLineEdit { border: 1px solid #bdc3c7; border-radius: 4px; padding: 5px 10px; background: white; color: #2c3e50; font-size: 14px; }");
    connect(m_searchBar, &QLineEdit::textChanged, this, &InventoryWidget::onSearchProduct);

    // BUTTONS
    m_btnAdd = new QPushButton("➕ Add Product", this);
    m_btnAdd->setFixedSize(140, 40);
    m_btnAdd->setCursor(Qt::PointingHandCursor);
    m_btnAdd->setStyleSheet("QPushButton { background-color: #27ae60; color: white; border-radius: 4px; font-weight: bold; padding: 5px; } QPushButton:hover { background-color: #219150; }");
    connect(m_btnAdd, &QPushButton::clicked, this, &InventoryWidget::onAddProduct);

    m_btnEdit = new QPushButton("✏ Edit Selected", this);
    m_btnEdit->setFixedSize(140, 40);
    m_btnEdit->setCursor(Qt::PointingHandCursor);
    m_btnEdit->setStyleSheet("QPushButton { background-color: #2980b9; color: white; border-radius: 4px; font-weight: bold; padding: 5px; } QPushButton:hover { background-color: #1c6ea4; }");
    connect(m_btnEdit, &QPushButton::clicked, this, &InventoryWidget::onEditProduct);

    m_btnDelete = new QPushButton("🗑 Delete Selected", this);
    m_btnDelete->setFixedSize(150, 40);
    m_btnDelete->setCursor(Qt::PointingHandCursor);
    m_btnDelete->setStyleSheet("QPushButton { background-color: #c0392b; color: white; border-radius: 4px; font-weight: bold; padding: 5px; } QPushButton:hover { background-color: #a93226; }");
    connect(m_btnDelete, &QPushButton::clicked, this, &InventoryWidget::onDeleteProduct);

    topLayout->addWidget(m_searchBar);
    topLayout->addWidget(m_btnEdit);
    topLayout->addWidget(m_btnDelete);
    topLayout->addWidget(m_btnAdd);

    // --- TABLE ---
    // Added "Barcode" to headers so it matches POS feel
    m_table = new QTableWidget(this);
    m_table->setColumnCount(6);
    m_table->setHorizontalHeaderLabels({"ID", "Barcode", "Product Name", "Buy Price", "Sell Price", "Stock Qty"});
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->verticalHeader()->setVisible(false);
    m_table->hideColumn(0); // Hide ID

    // --- STYLING ---
    m_table->setStyleSheet(R"(
        QTableWidget {
            background-color: white;
            alternate-background-color: #f0f3f5;
            color: #2c3e50;
            gridline-color: #e0e4e8;
            border: 1px solid #bdc3c7;
            font-size: 14px;
        }
        QHeaderView::section {
            background-color: #2c3e50;
            color: white;
            padding: 10px;
            font-weight: bold;
            border: none;
            border-right: 1px solid #34495e;
        }
        QTableWidget::item:selected {
            background-color: #3498db;
            color: white;
        }
    )");
    m_table->setAlternatingRowColors(true);

    mainLayout->addLayout(topLayout);
    mainLayout->addWidget(m_table);
}

void InventoryWidget::loadInventory(const QString &filter) {
    m_table->setRowCount(0);

    // Fetch currency
    QString currency = "Rs.";
    QSqlQuery setQ("SELECT currency_symbol FROM settings ORDER BY id DESC LIMIT 1");
    if(setQ.next() && !setQ.value(0).toString().isEmpty()) {
        currency = setQ.value(0).toString();
    }

    // Now query uses the CORRECTED column names from our repair function
    QString qStr = "SELECT id, barcode, name, buy_price, sell_price, stock_qty FROM products";
    if (!filter.isEmpty()) {
        qStr += " WHERE name LIKE '%" + filter + "%' OR barcode LIKE '%" + filter + "%'";
    }
    qStr += " ORDER BY id DESC";

    QSqlQuery q;
    if (!q.exec(qStr)) {
        // If this still fails, it means the repair didn't work or DB is locked.
        qDebug() << "Inventory Load Error: " << q.lastError().text();
        return;
    }

    int row = 0;
    while(q.next()) {
        m_table->insertRow(row);
        m_table->setItem(row, 0, new QTableWidgetItem(q.value(0).toString())); // ID

        QString barcode = q.value(1).toString();
        if(barcode.isEmpty()) barcode = "-";
        m_table->setItem(row, 1, new QTableWidgetItem(barcode)); // Barcode

        m_table->setItem(row, 2, new QTableWidgetItem(q.value(2).toString())); // Name

        // Prices
        m_table->setItem(row, 3, new QTableWidgetItem(currency + " " + q.value(3).toString())); // Buy
        m_table->setItem(row, 4, new QTableWidgetItem(currency + " " + q.value(4).toString())); // Sell

        // Stock Logic
        int stock = q.value(5).toInt();
        QTableWidgetItem *stockItem = new QTableWidgetItem(QString::number(stock));
        stockItem->setTextAlignment(Qt::AlignCenter);
        if(stock < 5) {
            stockItem->setForeground(QBrush(QColor("#e74c3c")));
            stockItem->setFont(QFont("Segoe UI", 10, QFont::Bold));
        } else {
            stockItem->setForeground(QBrush(QColor("#27ae60")));
            stockItem->setFont(QFont("Segoe UI", 10, QFont::Bold));
        }
        m_table->setItem(row, 5, stockItem);

        row++;
    }
}

void InventoryWidget::onAddProduct() {
    AddProductDialog dlg(this);
    if (dlg.exec() == QDialog::Accepted) {
        loadInventory();
    }
}

void InventoryWidget::onEditProduct() {
    int row = m_table->currentRow();
    if (row < 0) {
        showSafeInvWarning(this, "Select Product", "Please select a product from the list to edit.");
        return;
    }

    // 1. Get the ID from the hidden first column (Column 0)
    int id = m_table->item(row, 0)->text().toInt();

    // 2. Pass the ID to the Dialog so it knows to "Edit" instead of "Add"
    AddProductDialog dlg(this, id);

    if (dlg.exec() == QDialog::Accepted) {
        loadInventory(); // Refresh the table to show changes
    }
}

void InventoryWidget::onDeleteProduct() {
    int row = m_table->currentRow();
    if (row < 0) {
        showSafeInvWarning(this, "Select Product", "Please select a product to delete.");
        return;
    }

    QString name = m_table->item(row, 2)->text(); // Name is col 2 now
    int id = m_table->item(row, 0)->text().toInt();

    QMessageBox::StandardButton reply;
    reply = QMessageBox::question(this, "Confirm Delete",
                                  "Are you sure you want to delete <b>" + name + "</b>?",
                                  QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes) {
        QSqlQuery q;
        q.prepare("DELETE FROM products WHERE id = :id");
        q.bindValue(":id", id);
        if(q.exec()) {
            loadInventory();
        } else {
            showSafeInvWarning(this, "Error", "Failed to delete product.");
        }
    }
}

void InventoryWidget::onSearchProduct(const QString &text) {
    loadInventory(text);
}

void InventoryWidget::refresh() {
    loadInventory();
}