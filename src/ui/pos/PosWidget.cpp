#include "PosWidget.h"
#include "QuantityDialog.h"
#include "AddCustomerDialog.h"
#include "SelectCustomerDialog.h"
#include "PaymentDialog.h" // <--- The new popup
#include "../../db/DatabaseManager.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QHeaderView>
#include <QMessageBox>
#include <QDateTime>
#include <QDebug>
#include <QPushButton>
#include <QGraphicsDropShadowEffect>

PosWidget::PosWidget(QWidget *parent) : QWidget(parent) {
    setupUI();
    applyStyles();
    loadProducts();
}

void PosWidget::refresh() {
    loadProducts();
}

void PosWidget::setupUI() {
    // Parent = this (Memory Safe)
    QHBoxLayout *mainLayout = new QHBoxLayout(this);
    mainLayout->setSpacing(25);
    mainLayout->setContentsMargins(20, 20, 20, 20);

    // --- LEFT CARD (Product Catalog) ---
    QWidget *leftCard = new QWidget(this);
    leftCard->setObjectName("card");
    QVBoxLayout *leftLayout = new QVBoxLayout(leftCard);

    QLabel *lblCatalog = new QLabel("Product Catalog", leftCard);
    lblCatalog->setObjectName("headerTitle");

    m_searchBar = new QLineEdit(leftCard);
    m_searchBar->setPlaceholderText("🔍 Scan Barcode...");
    connect(m_searchBar, &QLineEdit::textChanged, this, &PosWidget::onSearchProduct);
    connect(m_searchBar, &QLineEdit::returnPressed, this, &PosWidget::onSearchReturnPressed);

    m_productTable = new QTableWidget(leftCard);
    m_productTable->setColumnCount(6);
    m_productTable->setHorizontalHeaderLabels({"ID", "Barcode", "Product Name", "Price", "Stock", "Cost"});
    m_productTable->verticalHeader()->setVisible(false);
    m_productTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_productTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_productTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_productTable->setColumnHidden(0, true);
    m_productTable->setColumnHidden(5, true);
    m_productTable->setFocusPolicy(Qt::NoFocus);

    m_btnAddManual = new QPushButton("Add to Bill  ➜", leftCard);
    m_btnAddManual->setCursor(Qt::PointingHandCursor);
    m_btnAddManual->setObjectName("btnAddManual");
    connect(m_btnAddManual, &QPushButton::clicked, this, &PosWidget::onAddToCart);

    leftLayout->addWidget(lblCatalog);
    leftLayout->addWidget(m_searchBar);
    leftLayout->addWidget(m_productTable);
    leftLayout->addWidget(m_btnAddManual);

    // --- RIGHT CARD (Billing Area) ---
    QWidget *rightCard = new QWidget(this);
    rightCard->setObjectName("card");
    QVBoxLayout *rightLayout = new QVBoxLayout(rightCard);

    // 1. Customer Panel
    m_customerPanel = new QWidget(rightCard);
    m_customerPanel->setObjectName("customerPanel");
    QHBoxLayout *custLayout = new QHBoxLayout(m_customerPanel);

    QLabel *icon = new QLabel("👤", m_customerPanel);
    m_customerNameLabel = new QLabel("Walk-in Customer", m_customerPanel);
    m_customerNameLabel->setStyleSheet("font-weight: bold; font-size: 16px;");

    m_btnChangeCustomer = new QPushButton("Change", m_customerPanel);
    m_btnChangeCustomer->setCursor(Qt::PointingHandCursor);
    m_btnChangeCustomer->setObjectName("btnSmall");
    connect(m_btnChangeCustomer, &QPushButton::clicked, this, &PosWidget::onChangeCustomer);

    custLayout->addWidget(icon);
    custLayout->addWidget(m_customerNameLabel);
    custLayout->addStretch();
    custLayout->addWidget(m_btnChangeCustomer);

    // 2. Bill Table
    m_cartTable = new QTableWidget(rightCard);
    m_cartTable->setColumnCount(6);
    m_cartTable->setHorizontalHeaderLabels({"ID", "Item", "Qty", "Price", "Total", "Cost"});
    m_cartTable->verticalHeader()->setVisible(false);
    m_cartTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_cartTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_cartTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_cartTable->setFocusPolicy(Qt::NoFocus);
    m_cartTable->setColumnHidden(0, true);
    m_cartTable->setColumnHidden(5, true);

    // 3. Remove Button (NEW)
    m_btnRemoveItem = new QPushButton("🗑 Remove Selected", rightCard);
    m_btnRemoveItem->setObjectName("btnDelete");
    m_btnRemoveItem->setCursor(Qt::PointingHandCursor);
    connect(m_btnRemoveItem, &QPushButton::clicked, this, &PosWidget::onRemoveCartItem);

    // 4. Total Box
    QWidget *totalBox = new QWidget(rightCard);
    totalBox->setObjectName("totalBox");
    QHBoxLayout *totalLayout = new QHBoxLayout(totalBox);

    m_totalLabel = new QLabel("Rs. 0", totalBox);
    m_totalLabel->setStyleSheet("color: white; font-size: 30px; font-weight: bold;");

    m_itemCountLabel = new QLabel("0 Items", totalBox);
    m_itemCountLabel->setStyleSheet("color: #ecf0f1; font-weight: bold;");

    QVBoxLayout *totalTextLayout = new QVBoxLayout;
    totalTextLayout->addWidget(new QLabel("NET TOTAL", totalBox));
    totalTextLayout->addWidget(m_itemCountLabel);

    totalLayout->addLayout(totalTextLayout);
    totalLayout->addStretch();
    totalLayout->addWidget(m_totalLabel);

    m_btnCheckout = new QPushButton("CHECKOUT", rightCard);
    m_btnCheckout->setObjectName("btnCheckout");
    m_btnCheckout->setCursor(Qt::PointingHandCursor);
    m_btnCheckout->setMinimumHeight(60);
    connect(m_btnCheckout, &QPushButton::clicked, this, &PosWidget::onCheckoutClicked);

    rightLayout->addWidget(m_customerPanel);
    rightLayout->addWidget(new QLabel("Current Bill:", rightCard));
    rightLayout->addWidget(m_cartTable);
    rightLayout->addWidget(m_btnRemoveItem); // Add Remove Button
    rightLayout->addWidget(totalBox);
    rightLayout->addWidget(m_btnCheckout);

    mainLayout->addWidget(leftCard, 6);
    mainLayout->addWidget(rightCard, 4);
}

void PosWidget::loadProducts() {
    // Optimize speed
    m_productTable->setSortingEnabled(false);
    m_productTable->setRowCount(0);

    QSqlQuery query("SELECT id, barcode, name, sell_price, stock_qty, cost_price FROM products ORDER BY name ASC");
    int row = 0;
    while(query.next()) {
        m_productTable->insertRow(row);
        int stock = query.value(4).toInt();
        double price = query.value(3).toDouble();

        // --- SOLD OUT LOGIC ---
        QString priceText = "Rs. " + QString::number(price);
        QColor rowColor = Qt::black;

        if (stock <= 0) {
            priceText = "SOLD OUT";
            rowColor = Qt::red; // Visual warning
        }

        auto createItem = [&](QString text) {
            QTableWidgetItem *item = new QTableWidgetItem(text);
            item->setTextAlignment(Qt::AlignCenter);
            item->setForeground(rowColor);
            return item;
        };

        m_productTable->setItem(row, 0, createItem(query.value(0).toString()));
        m_productTable->setItem(row, 1, createItem(query.value(1).toString()));
        m_productTable->setItem(row, 2, createItem(query.value(2).toString()));
        m_productTable->setItem(row, 3, createItem(priceText));
        m_productTable->setItem(row, 4, createItem(QString::number(stock)));
        m_productTable->setItem(row, 5, createItem(query.value(5).toString()));
        row++;
    }
    m_productTable->setSortingEnabled(true);
}

void PosWidget::onAddToCart() {
    int row = m_productTable->currentRow();
    if (row < 0) return;

    // Check Stock
    int stock = m_productTable->item(row, 4)->text().toInt();
    if (stock <= 0) {
        QMessageBox::warning(this, "Stock Error", "This item is SOLD OUT!");
        return;
    }

    QString name = m_productTable->item(row, 2)->text();
    double price = 0;
    QString priceStr = m_productTable->item(row, 3)->text();
    if (priceStr != "SOLD OUT") {
        price = priceStr.replace("Rs. ", "").toDouble();
    }

    QuantityDialog dlg(name, price, stock, this);
    if (dlg.exec() == QDialog::Accepted) {
        addProductToBill(row, dlg.getQuantity());
    }
}

void PosWidget::addProductToBill(int row, int quantity) {
    QString id = m_productTable->item(row, 0)->text();
    QString name = m_productTable->item(row, 2)->text();
    QString priceStr = m_productTable->item(row, 3)->text().replace("Rs. ", "");
    double price = priceStr.toDouble();
    double cost = m_productTable->item(row, 5)->text().toDouble();

    // Check if already in cart
    for(int i=0; i < m_cartTable->rowCount(); ++i) {
        if (m_cartTable->item(i, 0)->text() == id) {
            int currentQty = m_cartTable->item(i, 2)->text().toInt();
            int newQty = currentQty + quantity;
            int stock = m_productTable->item(row, 4)->text().toInt();

            if (newQty > stock) {
                QMessageBox::warning(this, "Limit", "Not enough stock!");
                return;
            }

            m_cartTable->item(i, 2)->setText(QString::number(newQty));
            m_cartTable->item(i, 4)->setText(QString::number(newQty * price));
            updateGrandTotal();
            return;
        }
    }

    // Add new row
    int newRow = m_cartTable->rowCount();
    m_cartTable->insertRow(newRow);

    auto createItem = [](QString text) {
        QTableWidgetItem *item = new QTableWidgetItem(text);
        item->setTextAlignment(Qt::AlignCenter);
        return item;
    };

    m_cartTable->setItem(newRow, 0, createItem(id));
    m_cartTable->setItem(newRow, 1, createItem(name));
    m_cartTable->setItem(newRow, 2, createItem(QString::number(quantity)));
    m_cartTable->setItem(newRow, 3, createItem(QString::number(price)));
    m_cartTable->setItem(newRow, 4, createItem(QString::number(price * quantity)));
    m_cartTable->setItem(newRow, 5, createItem(QString::number(cost)));
    updateGrandTotal();
}

void PosWidget::onRemoveCartItem() {
    int row = m_cartTable->currentRow();
    if (row >= 0) {
        m_cartTable->removeRow(row);
        updateGrandTotal();
    } else {
        QMessageBox::warning(this, "Select", "Please select an item from the bill to remove.");
    }
}

void PosWidget::updateGrandTotal() {
    double total = 0.0;
    int items = 0;
    for(int i=0; i < m_cartTable->rowCount(); ++i) {
        total += m_cartTable->item(i, 4)->text().toDouble();
        items += m_cartTable->item(i, 2)->text().toInt();
    }
    m_grandTotal = total;
    m_totalLabel->setText("Rs. " + QString::number(total));
    m_itemCountLabel->setText(QString::number(items) + " Items");
}

void PosWidget::onCheckoutClicked() {
    if (m_cartTable->rowCount() == 0) {
        QMessageBox::warning(this, "Empty", "The cart is empty!");
        return;
    }

    // Open Payment Popup
    PaymentDialog dlg(m_grandTotal, m_currentCustomerId, m_currentCustomerName, m_currentCustomerDebt, this);

    if (dlg.exec() == QDialog::Accepted) {
        processSale(dlg.getCashPaid(), dlg.getPaymentMode());
    }
}

void PosWidget::processSale(double cashPaid, const QString& mode) {
    // START TRANSACTION (Safe Saving)
    QSqlDatabase::database().transaction();

    // 1. Generate Invoice ID
    QString invoiceId = "INV-" + QDateTime::currentDateTime().toString("yyyyMMdd-hhmmss");
    QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");

    // 2. Insert into Sales
    QSqlQuery saleQuery;
    saleQuery.prepare("INSERT INTO sales (invoice_id, customer_id, total_amount, paid_amount, payment_mode, timestamp) "
                      "VALUES (:inv, :cid, :total, :paid, :mode, :time)");
    saleQuery.bindValue(":inv", invoiceId);
    saleQuery.bindValue(":cid", m_currentCustomerId);
    saleQuery.bindValue(":total", m_grandTotal);
    saleQuery.bindValue(":paid", cashPaid);
    saleQuery.bindValue(":mode", mode);
    saleQuery.bindValue(":time", timestamp);

    if (!saleQuery.exec()) {
        QSqlDatabase::database().rollback();
        QMessageBox::critical(this, "Error", "Failed to save sale: " + saleQuery.lastError().text());
        return;
    }
    int saleId = saleQuery.lastInsertId().toInt();

    // 3. Process Items (Save & Deduct Stock)
    for(int i=0; i<m_cartTable->rowCount(); ++i) {
        int prodId = m_cartTable->item(i, 0)->text().toInt();
        QString name = m_cartTable->item(i, 1)->text();
        int qty = m_cartTable->item(i, 2)->text().toInt();
        double price = m_cartTable->item(i, 3)->text().toDouble();
        double subtotal = m_cartTable->item(i, 4)->text().toDouble();

        // Save Item
        QSqlQuery itemQuery;
        itemQuery.prepare("INSERT INTO sale_items (sale_id, product_id, product_name, qty, price, subtotal) "
                          "VALUES (:sid, :pid, :name, :qty, :price, :sub)");
        itemQuery.bindValue(":sid", saleId);
        itemQuery.bindValue(":pid", prodId);
        itemQuery.bindValue(":name", name);
        itemQuery.bindValue(":qty", qty);
        itemQuery.bindValue(":price", price);
        itemQuery.bindValue(":sub", subtotal);
        itemQuery.exec();

        // Deduct Stock
        QSqlQuery stockQuery;
        stockQuery.prepare("UPDATE products SET stock_qty = stock_qty - :qty WHERE id = :id");
        stockQuery.bindValue(":qty", qty);
        stockQuery.bindValue(":id", prodId);
        stockQuery.exec();
    }

    // 4. Update Customer Debt (If Registered)
    if (m_currentCustomerId > 0) {
        double totalPayable = m_grandTotal + m_currentCustomerDebt; // Old Debt + New Bill
        double newBalance = totalPayable - cashPaid; // If +ve, it's new debt. If -ve, it's change given.

        double finalDebt = (newBalance > 0) ? newBalance : 0;

        QSqlQuery custQuery;
        // Update both DEBT and LAST PAYMENT DATE
        custQuery.prepare("UPDATE customers SET total_debt = :debt, last_payment_date = :date WHERE id = :id");
        custQuery.bindValue(":debt", finalDebt);
        custQuery.bindValue(":date", timestamp);
        custQuery.bindValue(":id", m_currentCustomerId);
        custQuery.exec();
    }

    QSqlDatabase::database().commit(); // Save Everything

    // 5. Reset UI
    m_cartTable->setRowCount(0);
    updateGrandTotal();
    loadProducts(); // Refresh stock in UI

    // Reset Customer to Walk-in
    m_currentCustomerId = 0;
    m_currentCustomerName = "Walk-in Customer";
    m_currentCustomerDebt = 0.0;
    m_customerNameLabel->setText(m_currentCustomerName);

    QMessageBox::information(this, "Success", "Sale Completed!\nInvoice: " + invoiceId);
}

void PosWidget::onChangeCustomer() {
    QMessageBox box(this);
    box.setText("Customer Selection");
    box.setStyleSheet("QPushButton { padding: 8px 15px; }");
    QPushButton *btnSelect = box.addButton("Select Existing Customer", QMessageBox::ActionRole);
    QPushButton *btnAdd = box.addButton("Add New Customer", QMessageBox::ActionRole);
    QPushButton *btnWalkIn = box.addButton("Reset to Walk-in", QMessageBox::ActionRole);
    QPushButton *btnCancel = box.addButton("Cancel", QMessageBox::RejectRole);

    box.exec();

    if (box.clickedButton() == btnWalkIn) {
        m_currentCustomerId = 0;
        m_currentCustomerName = "Walk-in Customer";
        m_currentCustomerDebt = 0;
        m_customerNameLabel->setText(m_currentCustomerName);
    }
    else if (box.clickedButton() == btnSelect) {
        SelectCustomerDialog dlg(this);
        if (dlg.exec() == QDialog::Accepted) {
            m_currentCustomerId = dlg.getSelectedId();
            m_currentCustomerName = dlg.getSelectedName();

            // FETCH DEBT FROM DB
            QSqlQuery q;
            q.prepare("SELECT total_debt FROM customers WHERE id = :id");
            q.bindValue(":id", m_currentCustomerId);
            if(q.exec() && q.next()) {
                m_currentCustomerDebt = q.value(0).toDouble();
            }

            m_customerNameLabel->setText(QString("%1 (Debt: %2)").arg(m_currentCustomerName).arg(m_currentCustomerDebt));
        }
    }
    else if (box.clickedButton() == btnAdd) {
        AddCustomerDialog dlg(this);
        if (dlg.exec() == QDialog::Accepted) {
            QSqlQuery query;
            query.prepare("INSERT INTO customers (name, phone, email, total_debt, debt_start_date) VALUES (:n, :p, :e, 0, :date)");
            query.bindValue(":n", dlg.getName());
            query.bindValue(":p", dlg.getPhone());
            query.bindValue(":e", dlg.getEmail());
            query.bindValue(":date", QDateTime::currentDateTime().toString("yyyy-MM-dd"));

            if(query.exec()) {
                m_currentCustomerId = query.lastInsertId().toInt();
                m_currentCustomerName = dlg.getName();
                m_currentCustomerDebt = 0;
                m_customerNameLabel->setText(m_currentCustomerName);
                QMessageBox::information(this, "Success", "Customer added and selected!");
            }
        }
    }
}

void PosWidget::onSearchProduct(const QString &text) {
    for(int i=0; i < m_productTable->rowCount(); ++i) {
        bool match = m_productTable->item(i, 2)->text().contains(text, Qt::CaseInsensitive) ||
                     m_productTable->item(i, 1)->text().contains(text, Qt::CaseInsensitive);
        m_productTable->setRowHidden(i, !match);
    }
}

void PosWidget::onSearchReturnPressed() {
    int visibleCount = 0;
    int targetRow = -1;
    for(int i=0; i < m_productTable->rowCount(); ++i) {
        if (!m_productTable->isRowHidden(i)) {
            visibleCount++;
            targetRow = i;
        }
    }
    if (visibleCount == 1) {
        onAddToCart();
        m_searchBar->clear();
    }
}

void PosWidget::applyStyles() {
    this->setStyleSheet(
        "PosWidget { background-color: #eef2f5; }"
        "QWidget#card { background-color: white; border-radius: 12px; border: 1px solid #dcdcdc; }"
        "QWidget#customerPanel { background-color: #f8f9fa; border-radius: 8px; border: 1px solid #e0e0e0; }"
        "QPushButton#btnSmall { background-color: #34495e; color: white; padding: 5px 15px; border-radius: 4px; font-size: 13px; border: none; font-weight: bold; }"
        "QPushButton#btnDelete { background-color: #e74c3c; color: white; padding: 8px; border-radius: 4px; font-weight: bold; border: none; margin-top: 5px; }"
        "QPushButton#btnDelete:hover { background-color: #c0392b; }"
        "QLabel#headerTitle { font-size: 22px; font-weight: bold; color: #2c3e50; }"
        "QLineEdit { padding: 12px; border: 2px solid #e0e0e0; border-radius: 8px; font-size: 15px; background: #fdfdfd; color: black; }"
        "QTableWidget { background-color: white; border: none; font-size: 14px; color: black; }"
        "QWidget#totalBox { background-color: #2c3e50; border-radius: 10px; padding: 15px; }"
        "QPushButton#btnAddManual { background-color: #3498db; color: white; padding: 12px; border-radius: 8px; font-weight: bold; border:none; }"
        "QPushButton#btnCheckout { background-color: #27ae60; color: white; font-size: 22px; font-weight: bold; border-radius: 10px; border:none; }"
        "QPushButton#btnCheckout:hover { background-color: #219150; }"
    );
}