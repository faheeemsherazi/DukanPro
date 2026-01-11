#include "PosWidget.h"
#include "QuantityDialog.h"
#include "AddCustomerDialog.h"
#include "SelectCustomerDialog.h"
#include "../../db/DatabaseManager.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QHeaderView>
#include <QMessageBox>
#include <QPushButton>
#include <QGraphicsDropShadowEffect>
#include <QInputDialog>

PosWidget::PosWidget(QWidget *parent) : QWidget(parent) {
    setupUI();
    applyStyles();
    loadProducts();
}

// Allow Dashboard to refresh the product list
void PosWidget::refresh() {
    loadProducts();
}

void PosWidget::setupUI() {
    // Explicit Parent: this (Helps memory management)
    QHBoxLayout *mainLayout = new QHBoxLayout(this);
    mainLayout->setSpacing(25);
    mainLayout->setContentsMargins(20, 20, 20, 20);

    // ================= LEFT CARD (Catalog) =================
    QWidget *leftCard = new QWidget(this);
    leftCard->setObjectName("card");
    QVBoxLayout *leftLayout = new QVBoxLayout(leftCard);

    QLabel *lblCatalog = new QLabel("Product Catalog", leftCard);
    lblCatalog->setObjectName("headerTitle");

    m_searchBar = new QLineEdit(leftCard);
    m_searchBar->setPlaceholderText("🔍 Scan Barcode or Search Item...");
    m_searchBar->setClearButtonEnabled(true);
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
    m_productTable->setColumnHidden(5, true); // Hide Cost
    m_productTable->setFocusPolicy(Qt::NoFocus);
    m_productTable->horizontalHeader()->setFixedHeight(45);

    m_btnAddManual = new QPushButton("Add to Bill  ➜", leftCard);
    m_btnAddManual->setCursor(Qt::PointingHandCursor);
    m_btnAddManual->setObjectName("btnAddManual");
    connect(m_btnAddManual, &QPushButton::clicked, this, &PosWidget::onAddToCart);

    leftLayout->addWidget(lblCatalog);
    leftLayout->addWidget(m_searchBar);
    leftLayout->addWidget(m_productTable);
    leftLayout->addWidget(m_btnAddManual);

    // ================= RIGHT CARD (Bill) =================
    QWidget *rightCard = new QWidget(this);
    rightCard->setObjectName("card");
    QVBoxLayout *rightLayout = new QVBoxLayout(rightCard);

    // --- CUSTOMER PANEL ---
    m_customerPanel = new QWidget(rightCard);
    m_customerPanel->setObjectName("customerPanel");
    m_customerPanel->setFixedHeight(60);
    QHBoxLayout *custLayout = new QHBoxLayout(m_customerPanel);
    custLayout->setContentsMargins(15, 5, 15, 5);

    QLabel *icon = new QLabel("👤", m_customerPanel);
    icon->setStyleSheet("font-size: 20px;");

    m_customerNameLabel = new QLabel("Walk-in Customer", m_customerPanel);
    m_customerNameLabel->setStyleSheet("font-weight: bold; font-size: 16px; color: #2c3e50; margin-left: 5px;");

    m_btnChangeCustomer = new QPushButton("Change", m_customerPanel);
    m_btnChangeCustomer->setCursor(Qt::PointingHandCursor);
    m_btnChangeCustomer->setObjectName("btnSmall");
    connect(m_btnChangeCustomer, &QPushButton::clicked, this, &PosWidget::onChangeCustomer);

    custLayout->addWidget(icon);
    custLayout->addWidget(m_customerNameLabel);
    custLayout->addStretch();
    custLayout->addWidget(m_btnChangeCustomer);
    // ----------------------

    QLabel *lblBill = new QLabel("Current Bill", rightCard);
    lblBill->setObjectName("headerTitle");

    m_itemCountLabel = new QLabel("0 Items", rightCard);
    m_itemCountLabel->setStyleSheet("color: #7f8c8d; font-size: 14px; font-weight: bold;");

    QHBoxLayout *billHeader = new QHBoxLayout();
    billHeader->addWidget(lblBill);
    billHeader->addStretch();
    billHeader->addWidget(m_itemCountLabel);

    m_cartTable = new QTableWidget(rightCard);
    m_cartTable->setColumnCount(6);
    m_cartTable->setHorizontalHeaderLabels({"ID", "Item", "Qty", "Price", "Total", "Cost"});

    m_cartTable->verticalHeader()->setVisible(false);
    m_cartTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_cartTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_cartTable->setFocusPolicy(Qt::NoFocus);
    m_cartTable->horizontalHeader()->setFixedHeight(40);
    m_cartTable->setColumnHidden(0, true);
    m_cartTable->setColumnHidden(5, true);

    QWidget *totalBox = new QWidget(rightCard);
    totalBox->setObjectName("totalBox");
    totalBox->setFixedHeight(100);
    QHBoxLayout *totalLayout = new QHBoxLayout(totalBox);

    QLabel *lblTotalText = new QLabel("NET TOTAL", totalBox);
    lblTotalText->setStyleSheet("color: white; font-size: 18px; font-weight: bold;");

    m_totalLabel = new QLabel("Rs. 0", totalBox);
    m_totalLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_totalLabel->setStyleSheet("color: white; font-size: 36px; font-weight: bold;");

    totalLayout->addWidget(lblTotalText);
    totalLayout->addStretch();
    totalLayout->addWidget(m_totalLabel);

    m_btnCheckout = new QPushButton("CHECKOUT", rightCard);
    m_btnCheckout->setObjectName("btnCheckout");
    m_btnCheckout->setMinimumHeight(65);
    m_btnCheckout->setCursor(Qt::PointingHandCursor);
    connect(m_btnCheckout, &QPushButton::clicked, this, &PosWidget::onCheckoutClicked);

    rightLayout->addWidget(m_customerPanel);
    rightLayout->addSpacing(10);
    rightLayout->addLayout(billHeader);
    rightLayout->addWidget(m_cartTable);
    rightLayout->addSpacing(10);
    rightLayout->addWidget(totalBox);
    rightLayout->addSpacing(5);
    rightLayout->addWidget(m_btnCheckout);

    mainLayout->addWidget(leftCard, 6);
    mainLayout->addWidget(rightCard, 4);
}

// -------------------------------------------------------------
// UPDATED CUSTOMER SELECTION LOGIC
// -------------------------------------------------------------
void PosWidget::onChangeCustomer() {
    QMessageBox box(this);
    box.setWindowTitle(" ");
    box.setTextFormat(Qt::RichText);
    box.setText("<h3 style='margin:0;'>Customer Selection</h3>");
    box.setStandardButtons(QMessageBox::NoButton);

    // Buttons for different actions
    QPushButton *btnSelect = box.addButton("Select Existing Customer", QMessageBox::ActionRole);
    QPushButton *btnAdd = box.addButton("Add New Customer", QMessageBox::ActionRole);
    QPushButton *btnWalkIn = box.addButton("Reset to Walk-in", QMessageBox::ActionRole);
    QPushButton *btnCancel = box.addButton("Cancel", QMessageBox::RejectRole);

    // Tiny style fix for the message box buttons
    box.setStyleSheet("QPushButton { padding: 6px 15px; }");

    box.exec();

    if (box.clickedButton() == btnWalkIn) {
        m_currentCustomerId = 0;
        m_currentCustomerName = "Walk-in Customer";
        m_customerNameLabel->setText(m_currentCustomerName);
    }
    else if (box.clickedButton() == btnSelect) {
        // --- USE THE NEW SEARCH DIALOG ---
        SelectCustomerDialog dlg(this);
        if (dlg.exec() == QDialog::Accepted) {

            // Get data from the beautiful dialog
            m_currentCustomerId = dlg.getSelectedId();
            m_currentCustomerName = dlg.getSelectedName();

            // Update UI
            m_customerNameLabel->setText(m_currentCustomerName);
        }
    }
    else if (box.clickedButton() == btnAdd) {
        // Use the Add Customer Dialog
        AddCustomerDialog dlg(this);
        if (dlg.exec() == QDialog::Accepted) {
            QSqlQuery query;
            query.prepare("INSERT INTO customers (name, phone, email) VALUES (:n, :p, :e)");
            query.bindValue(":n", dlg.getName());
            query.bindValue(":p", dlg.getPhone());
            query.bindValue(":e", dlg.getEmail());

            if(query.exec()) {
                m_currentCustomerId = query.lastInsertId().toInt();
                m_currentCustomerName = dlg.getName();
                m_customerNameLabel->setText(m_currentCustomerName);
                QMessageBox::information(this, "Success", "Customer added and selected!");
            } else {
                QMessageBox::critical(this, "Error", "Database Error: " + query.lastError().text());
            }
        }
    }
}

// -------------------------------------------------------------
// OPTIMIZED LOAD PRODUCTS (Fixes Hang Issue)
// -------------------------------------------------------------
void PosWidget::loadProducts() {
    // 1. Disable sorting while inserting data.
    // This stops the "Hang" when loading many items.
    m_productTable->setSortingEnabled(false);
    m_productTable->setRowCount(0);

    QSqlQuery query("SELECT id, barcode, name, sell_price, stock_qty, cost_price FROM products ORDER BY name ASC");

    int row = 0;
    while(query.next()) {
        m_productTable->insertRow(row);

        auto createItem = [](QString text) {
            QTableWidgetItem *item = new QTableWidgetItem(text);
            item->setTextAlignment(Qt::AlignCenter);
            return item;
        };

        m_productTable->setItem(row, 0, createItem(query.value(0).toString()));
        m_productTable->setItem(row, 1, createItem(query.value(1).toString()));
        m_productTable->setItem(row, 2, createItem(query.value(2).toString()));
        m_productTable->setItem(row, 3, createItem("Rs. " + query.value(3).toString()));

        int stock = query.value(4).toInt();
        QTableWidgetItem *stockItem = createItem(QString::number(stock));
        if (stock < 5) stockItem->setForeground(QColor("red"));
        m_productTable->setItem(row, 4, stockItem);

        m_productTable->setItem(row, 5, createItem(query.value(5).toString()));

        row++;
    }
    // 2. Re-enable sorting (Optional, keep false if you prefer speed over sorting)
    m_productTable->setSortingEnabled(true);
}

void PosWidget::onSearchProduct(const QString &text) {
    for(int i=0; i < m_productTable->rowCount(); ++i) {
        bool match = m_productTable->item(i, 2)->text().contains(text, Qt::CaseInsensitive) ||
                     m_productTable->item(i, 1)->text().contains(text, Qt::CaseInsensitive);
        m_productTable->setRowHidden(i, !match);
    }
}

void PosWidget::onAddToCart() {
    int row = m_productTable->currentRow();
    if (row < 0) {
        QMessageBox::warning(this, "Select Item", "Please select a product first.");
        return;
    }
    QString name = m_productTable->item(row, 2)->text();
    double price = m_productTable->item(row, 3)->text().replace("Rs. ", "").toDouble();
    int stock = m_productTable->item(row, 4)->text().toInt();

    QuantityDialog dlg(name, price, stock, this);
    if (dlg.exec() == QDialog::Accepted) {
        addProductToBill(row, dlg.getQuantity());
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
        addProductToBill(targetRow, 1);
        m_searchBar->clear();
    }
}

void PosWidget::addProductToBill(int row, int quantity) {
    QString id = m_productTable->item(row, 0)->text();
    QString name = m_productTable->item(row, 2)->text();
    double price = m_productTable->item(row, 3)->text().replace("Rs. ", "").toDouble();
    double cost = m_productTable->item(row, 5)->text().toDouble();

    for(int i=0; i < m_cartTable->rowCount(); ++i) {
        if (m_cartTable->item(i, 0)->text() == id) {
            int currentQty = m_cartTable->item(i, 2)->text().toInt();
            int newQty = currentQty + quantity;
            double newTotal = newQty * price;
            m_cartTable->item(i, 2)->setText(QString::number(newQty));
            m_cartTable->item(i, 4)->setText(QString::number(newTotal));
            updateGrandTotal();
            return;
        }
    }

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

void PosWidget::updateGrandTotal() {
    double total = 0.0;
    int itemCount = 0;
    for(int i=0; i < m_cartTable->rowCount(); ++i) {
        total += m_cartTable->item(i, 4)->text().toDouble();
        itemCount += m_cartTable->item(i, 2)->text().toInt();
    }
    m_grandTotal = total;
    m_totalLabel->setText("Rs. " + QString::number(total));
    m_itemCountLabel->setText(QString::number(itemCount) + " Items");
}

void PosWidget::onCheckoutClicked() {
    QMessageBox::information(this, "Checkout", "Ready to print bill for: " + m_currentCustomerName);
}

void PosWidget::applyStyles() {
    this->setStyleSheet(
        "PosWidget { background-color: #eef2f5; }"
        "QWidget#card { background-color: white; border-radius: 12px; border: 1px solid #dcdcdc; }"
        "QWidget#customerPanel { background-color: #f8f9fa; border-radius: 8px; border: 1px solid #e0e0e0; }"
        "QPushButton#btnSmall { background-color: #34495e; color: white; padding: 5px 15px; border-radius: 4px; font-size: 13px; border: none; font-weight: bold; }"
        "QPushButton#btnSmall:hover { background-color: #2c3e50; }"
        "QLabel#headerTitle { font-size: 22px; font-weight: bold; color: #2c3e50; }"
        "QLineEdit { padding: 12px; border: 2px solid #e0e0e0; border-radius: 8px; font-size: 15px; background: #fdfdfd; color: black; }"
        "QLineEdit:focus { border: 2px solid #3498db; background: white; }"
        "QTableWidget { background-color: white; border: none; font-size: 14px; color: black; gridline-color: #f0f0f0; }"
        "QHeaderView::section { background-color: #f8f9fa; padding: 8px; border: none; font-weight: bold; color: #555; border-bottom: 2px solid #eee; }"
        "QTableWidget::item { padding: 8px; border-bottom: 1px solid #f0f0f0; }"
        "QWidget#totalBox { background-color: #2c3e50; border-radius: 10px; padding: 15px; margin-bottom: 10px; }"
        "QPushButton#btnAddManual { background-color: #3498db; color: white; padding: 12px; border-radius: 8px; font-weight: bold; border:none; font-size: 15px; }"
        "QPushButton#btnAddManual:hover { background-color: #2980b9; }"
        "QPushButton#btnCheckout { background-color: #27ae60; color: white; font-size: 22px; font-weight: bold; border-radius: 10px; border:none; }"
        "QPushButton#btnCheckout:hover { background-color: #219150; }"
    );
}