#include "PosWidget.h"
#include "../../db/DatabaseManager.h"
#include "QuantityDialog.h"
#include "PaymentDialog.h"
#include "SelectCustomerDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QDesktopServices>
#include <QUrl>
#include <QUrlQuery> // <--- Added for safe WhatsApp links
#include <QFile>
#include <QTextStream>
#include <QDir>
#include <QStandardPaths>
#include <QDateTime>

PosWidget::PosWidget(QWidget *parent) : QWidget(parent) {
    setupUI();
    m_searchTimer = new QTimer(this);
    m_searchTimer->setSingleShot(true);
    connect(m_searchTimer, &QTimer::timeout, this, &PosWidget::executeSearch);

    updateProductTable();
    applyStyles();
    m_selectedCustomerId = 0;
}

void PosWidget::setupUI() {
    QHBoxLayout *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    // LEFT PANEL
    QWidget *leftPanel = new QWidget(this);
    QVBoxLayout *leftLayout = new QVBoxLayout(leftPanel);

    QLabel *lblCatalog = new QLabel("Product Catalog", this);
    lblCatalog->setObjectName("header");

    m_searchBar = new QLineEdit(this);
    m_searchBar->setPlaceholderText("Scan Barcode or Search...");
    connect(m_searchBar, &QLineEdit::textChanged, this, &PosWidget::onSearchProduct);

    m_productTable = new QTableWidget(this);
    m_productTable->setColumnCount(4);
    m_productTable->setHorizontalHeaderLabels({"Barcode", "Name", "Price", "Stock"});
    m_productTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_productTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_productTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_productTable->verticalHeader()->setVisible(false);

    QPushButton *btnAddToBill = new QPushButton("Add to Bill ➡", this);
    btnAddToBill->setObjectName("btnPrimary");
    connect(btnAddToBill, &QPushButton::clicked, this, &PosWidget::onAddToBill);

    leftLayout->addWidget(lblCatalog);
    leftLayout->addWidget(m_searchBar);
    leftLayout->addWidget(m_productTable);
    leftLayout->addWidget(btnAddToBill);

    // RIGHT PANEL
    QWidget *rightPanel = new QWidget(this);
    rightPanel->setObjectName("rightPanel");
    QVBoxLayout *rightLayout = new QVBoxLayout(rightPanel);

    QHBoxLayout *custLayout = new QHBoxLayout;
    m_lblCustomerName = new QLabel("Walk-in Customer", this);
    m_lblCustomerName->setStyleSheet("font-weight: bold; font-size: 14px;");

    QPushButton *btnSelectCust = new QPushButton("Change", this);
    btnSelectCust->setObjectName("btnChange");
    btnSelectCust->setFixedSize(80, 30);
    btnSelectCust->setCursor(Qt::PointingHandCursor);
    connect(btnSelectCust, &QPushButton::clicked, this, &PosWidget::onSelectCustomer);

    custLayout->addWidget(new QLabel("👤"));
    custLayout->addWidget(m_lblCustomerName);
    custLayout->addStretch();
    custLayout->addWidget(btnSelectCust);

    m_cartTable = new QTableWidget(this);
    m_cartTable->setColumnCount(4);
    m_cartTable->setHorizontalHeaderLabels({"Item", "Qty", "Price", "Total"});
    m_cartTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_cartTable->verticalHeader()->setVisible(false);
    m_cartTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_cartTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    QPushButton *btnRemove = new QPushButton("🗑 Remove Selected", this);
    btnRemove->setObjectName("btnDanger");
    connect(btnRemove, &QPushButton::clicked, this, &PosWidget::onRemoveItem);

    QWidget *totalBox = new QWidget(this);
    totalBox->setObjectName("totalBox");
    QHBoxLayout *totalLayout = new QHBoxLayout(totalBox);

    QLabel *lblNet = new QLabel("NET TOTAL", totalBox);
    lblNet->setStyleSheet("color: white; font-weight: bold; background-color: transparent;");

    m_totalLabel = new QLabel("Rs. 0", totalBox);
    m_totalLabel->setAlignment(Qt::AlignRight);
    m_totalLabel->setStyleSheet("font-size: 24px; font-weight: bold; color: white; background-color: transparent;");

    totalLayout->addWidget(lblNet);
    totalLayout->addStretch();
    totalLayout->addWidget(m_totalLabel);

    QPushButton *btnCheckout = new QPushButton("CHECKOUT", this);
    btnCheckout->setObjectName("btnCheckout");
    connect(btnCheckout, &QPushButton::clicked, this, &PosWidget::onCheckoutClicked);

    rightLayout->addLayout(custLayout);
    rightLayout->addWidget(m_cartTable);
    rightLayout->addWidget(btnRemove);
    rightLayout->addWidget(totalBox);
    rightLayout->addWidget(btnCheckout);

    mainLayout->addWidget(leftPanel, 60);
    mainLayout->addWidget(rightPanel, 40);
}

void PosWidget::onSearchProduct() { m_searchTimer->start(300); }
void PosWidget::executeSearch() { updateProductTable(m_searchBar->text()); }

void PosWidget::updateProductTable(const QString &filter) {
    m_productTable->setRowCount(0);
    QString qStr = "SELECT barcode, name, sell_price, stock_qty FROM products";
    if (!filter.isEmpty()) qStr += " WHERE name LIKE '%" + filter + "%' OR barcode LIKE '%" + filter + "%'";

    QSqlQuery query(qStr);
    int row = 0;
    while (query.next()) {
        m_productTable->insertRow(row);
        m_productTable->setItem(row, 0, new QTableWidgetItem(query.value(0).toString()));
        m_productTable->setItem(row, 1, new QTableWidgetItem(query.value(1).toString()));
        m_productTable->setItem(row, 2, new QTableWidgetItem("Rs. " + query.value(2).toString()));

        int stock = query.value(3).toInt();
        QTableWidgetItem *stockItem = new QTableWidgetItem(QString::number(stock));
        if (stock < 5) stockItem->setForeground(QColor("red"));
        m_productTable->setItem(row, 3, stockItem);
        row++;
    }
}

void PosWidget::onAddToBill() {
    int row = m_productTable->currentRow();
    if (row < 0) return;

    QString barcode = m_productTable->item(row, 0)->text();
    QString name = m_productTable->item(row, 1)->text();
    double price = m_productTable->item(row, 2)->text().remove("Rs. ").toDouble();

    QuantityDialog dlg(this);
    if (dlg.exec() == QDialog::Accepted) {
        int qty = dlg.getQuantity();
        CartItem item = {barcode, name, price, qty, price * qty};
        m_cartItems.append(item);
        updateCartTable();
        calculateTotals();
    }
}

void PosWidget::updateCartTable() {
    m_cartTable->setRowCount(0);
    int row = 0;
    for (const auto &item : m_cartItems) {
        m_cartTable->insertRow(row);
        m_cartTable->setItem(row, 0, new QTableWidgetItem(item.name));
        m_cartTable->setItem(row, 1, new QTableWidgetItem(QString::number(item.qty)));
        m_cartTable->setItem(row, 2, new QTableWidgetItem(QString::number(item.price)));
        m_cartTable->setItem(row, 3, new QTableWidgetItem(QString::number(item.subtotal)));
        row++;
    }
}

void PosWidget::calculateTotals() {
    double total = 0;
    for (const auto &i : m_cartItems) total += i.subtotal;
    m_totalLabel->setText("Rs. " + QString::number(total));
}

void PosWidget::onRemoveItem() {
    int row = m_cartTable->currentRow();
    if (row >= 0) {
        m_cartItems.removeAt(row);
        updateCartTable();
        calculateTotals();
    }
}

void PosWidget::onSelectCustomer() {
    SelectCustomerDialog dlg(this);
    if (dlg.exec() == QDialog::Accepted) {
        m_selectedCustomerId = dlg.getSelectedId();
        m_selectedCustomerName = dlg.getSelectedName();
        m_lblCustomerName->setText(m_selectedCustomerName);
    }
}

void PosWidget::onCheckoutClicked() {
    if (m_cartItems.isEmpty()) return;

    double billTotal = 0;
    for (auto &item : m_cartItems) billTotal += item.subtotal;

    int custId = 0;
    QString custName = "Walk-in Customer";
    QString custPhone = ""; // Store phone for WhatsApp
    double oldDebt = 0;

    // 1. Get Customer Details
    if (m_selectedCustomerId > 0) {
        custId = m_selectedCustomerId;
        custName = m_selectedCustomerName;
        QSqlQuery q;
        q.exec(QString("SELECT total_debt, phone FROM customers WHERE id=%1").arg(custId));
        if(q.next()) {
            oldDebt = q.value(0).toDouble();
            custPhone = q.value(1).toString();
        }
    }

    PaymentDialog dlg(billTotal, custId, custName, oldDebt, this);
    if (dlg.exec() == QDialog::Accepted) {
        double tendered = dlg.getCashPaid();
        QString mode = dlg.getPaymentMode();
        double grandTotal = qRound64((billTotal + oldDebt) * 100) / 100.0;
        double paid = qMin(tendered, grandTotal);
        double change = qRound64((tendered - paid) * 100) / 100.0;
        double newBalance = qRound64((grandTotal - paid) * 100) / 100.0;
        double finalDebt = (newBalance > 0) ? newBalance : 0;

        // 2. Save to Database
        auto db = QSqlDatabase::database();
        auto failed = [this, &db](bool rollback) {
            if (rollback) db.rollback();
            QMessageBox::critical(this, "Sale not confirmed",
                "Check stock and database access. Reconcile any external payment before retrying. Do not charge twice.");
        };
        if (!db.transaction()) return failed(false);

        QSqlQuery qSale;
        qSale.prepare("INSERT INTO sales (timestamp, customer_id, total_amount, paid_amount, payment_mode) VALUES (datetime('now'), :cid, :total, :paid, :mode)");
        qSale.bindValue(":cid", custId);
        qSale.bindValue(":total", billTotal);
        qSale.bindValue(":paid", paid);
        qSale.bindValue(":mode", mode);
        if (!qSale.exec() || qSale.numRowsAffected() != 1) return failed(true);
        int saleId = qSale.lastInsertId().toInt();

        for (const auto &item : m_cartItems) {
            QSqlQuery qItem;
            qItem.prepare("INSERT INTO sale_items (sale_id, product_id, product_name, qty, price, subtotal) VALUES (:sid, :pid, :name, :qty, :price, :sub)");
            qItem.bindValue(":sid", saleId);
            qItem.bindValue(":pid", item.barcode);
            qItem.bindValue(":name", item.name);
            qItem.bindValue(":qty", item.qty);
            qItem.bindValue(":price", item.price);
            qItem.bindValue(":sub", item.subtotal);
            if (!qItem.exec() || qItem.numRowsAffected() != 1) return failed(true);

            QSqlQuery qStock;
            qStock.prepare("UPDATE products SET stock_qty = stock_qty - :qty WHERE barcode = :code AND stock_qty >= :qty");
            qStock.bindValue(":qty", item.qty);
            qStock.bindValue(":code", item.barcode);
            if (!qStock.exec() || qStock.numRowsAffected() != 1) return failed(true);
        }

        if (custId > 0) {
            QSqlQuery qDebt;
            qDebt.prepare("UPDATE customers SET total_debt = :d, last_payment_date = datetime('now') WHERE id = :id");
            qDebt.bindValue(":d", finalDebt);
            qDebt.bindValue(":id", custId);
            if (!qDebt.exec() || qDebt.numRowsAffected() != 1) return failed(true);
        }
        if (!db.commit()) return failed(true);

        // 3. Update UI & Shout to Dashboard
        updateProductTable();
        emit databaseUpdated();

        // 4. ASK THE SHOPKEEPER: PRINT OR WHATSAPP?
        QMessageBox msgBox(this);
        msgBox.setWindowTitle("Sale Complete");
        msgBox.setText("Transaction saved successfully.\nHow do you want to provide the receipt?");
        msgBox.setIcon(QMessageBox::Question);

        QPushButton *btnPrint = msgBox.addButton("🖨 Print Receipt", QMessageBox::ActionRole);
        QPushButton *btnWhatsApp = msgBox.addButton("📱 WhatsApp", QMessageBox::ActionRole);
        QPushButton *btnClose = msgBox.addButton("Close", QMessageBox::RejectRole);

        msgBox.exec();

        if (msgBox.clickedButton() == btnPrint) {
            // --- GENERATE HTML PDF ---
            QString receiptPath = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + "/receipt_" + QString::number(saleId) + ".html";
            QFile file(receiptPath);
            if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
                QTextStream out(&file);
                QString shopName = "DukanPro Store";
                QSqlQuery shopQ("SELECT shop_name FROM settings WHERE id=1");
                if(shopQ.next()) shopName = shopQ.value(0).toString();

                out << "<html><head><style>body { font-family: monospace; width: 300px; margin: auto; border: 1px dashed #000; padding: 15px; } h2 { text-align: center; margin: 0; } table { width: 100%; border-collapse: collapse; margin-top: 10px; } th { border-bottom: 1px solid #000; text-align: left; } td { text-align: left; padding: 4px 0; } .right { text-align: right; } .line { border-top: 1px solid #000; margin: 10px 0; } .bold { font-weight: bold; }</style></head><body>";
                out << "<h2>" << shopName << "</h2>";
                out << "<p style='text-align:center'>Receipt #: " << saleId << "<br>" << QDateTime::currentDateTime().toString("dd-MMM-yyyy hh:mm AP") << "</p><hr>";
                out << "<p><b>Customer:</b> " << custName << "</p>";
                out << "<table><tr><th>Item</th><th>Qty</th><th class='right'>Total</th></tr>";
                for (const auto &item : m_cartItems) {
                    out << "<tr><td>" << item.name << "</td><td>" << item.qty << "</td><td class='right'>" << item.subtotal << "</td></tr>";
                }
                out << "</table><div class='line'></div><table>";
                out << "<tr><td>Current Bill:</td><td class='right'>" << billTotal << "</td></tr>";
                if (custId > 0) {
                    out << "<tr><td>Prev Balance:</td><td class='right'>" << oldDebt << "</td></tr>";
                    out << "<tr class='bold'><td>Grand Total:</td><td class='right'>" << grandTotal << "</td></tr>";
                }
                out << "<tr><td>Method</td><td>" << mode << "</td></tr>";
                if (change > 0) out << "<tr><td>Change</td><td>" << change << "</td></tr>";
                out << "<tr><td>Paid:</td><td class='right'>" << paid << "</td></tr>";
                if (custId > 0) out << "<tr class='bold'><td>Balance:</td><td class='right'>" << newBalance << "</td></tr>";
                out << "</table><br><p style='text-align:center'>Thank You!</p></body></html>";
                file.close();
                QDesktopServices::openUrl(QUrl::fromLocalFile(receiptPath));
            }
        }
        else if (msgBox.clickedButton() == btnWhatsApp) {
            // --- GENERATE WHATSAPP TEXT ---
            QString shopName = "DukanPro Store"; // Default
            QSqlQuery shopQ("SELECT shop_name FROM settings WHERE id=1");
            if(shopQ.next()) shopName = shopQ.value(0).toString();

            // Bold Title using Asterisks (*)
            QString text = "*" + shopName + "*\n";
            text += "Receipt #: " + QString::number(saleId) + "\n";
            text += "Date: " + QDateTime::currentDateTime().toString("dd-MMM-yyyy hh:mm AP") + "\n";
            text += "Customer: " + custName + "\n";
            text += "-------------------\n";

            // Loop Items
            for (const auto &item : m_cartItems) {
                // Example: Milk (2) : 200
                text += item.name + " (" + QString::number(item.qty) + ") : " + QString::number(item.subtotal) + "\n";
            }
            text += "-------------------\n";

            // Math
            text += "Current Bill: " + QString::number(billTotal) + "\n";
            if (custId > 0) {
                text += "Prev Balance: " + QString::number(oldDebt) + "\n";
                text += "*Grand Total: " + QString::number(grandTotal) + "*\n";
            }
            text += "Method: " + mode + "\n";
            if (change > 0) text += "Change: " + QString::number(change, 'f', 2) + "\n";
            text += "Paid: " + QString::number(paid) + "\n";
            if (custId > 0) {
                text += "Remaining: " + QString::number(newBalance) + "\n";
            }
            text += "\nThank you for your business!";

            // Prepare Phone Number (Remove spaces, convert 0 to 92)
            if (custPhone.isEmpty()) custPhone = "00000000000"; // Fallback
            if (custPhone.startsWith("0")) custPhone.replace(0, 1, "92");
            custPhone = custPhone.remove(" ").remove("-");

            // Open WhatsApp Web
            QUrl url("https://wa.me/" + custPhone);
            QUrlQuery query;
            query.addQueryItem("text", text);
            url.setQuery(query);

            QDesktopServices::openUrl(url);
        }

        // 5. Reset UI
        m_cartItems.clear();
        updateCartTable();
        calculateTotals();
        m_selectedCustomerId = 0;
        m_selectedCustomerName = "";
        m_lblCustomerName->setText("Walk-in Customer");
    }
}

void PosWidget::applyStyles() {
    this->setStyleSheet(
        "QWidget { color: #2c3e50; }"
        "QLabel#header { font-size: 20px; font-weight: bold; color: #2c3e50; margin-bottom: 10px; }"
        "QLineEdit { padding: 10px; border: 1px solid #bdc3c7; border-radius: 4px; background: white; color: black; }"
        "QTableWidget { background-color: white; alternate-background-color: #f9f9f9; color: black; border: 1px solid #bdc3c7; }"
        "QHeaderView::section { background-color: #34495e; color: white; padding: 8px; font-weight: bold; }"
        "QPushButton { padding: 10px; border-radius: 4px; font-weight: bold; color: white; background-color: #95a5a6; }"
        "QPushButton#btnPrimary { background-color: #3498db; }"
        "QPushButton#btnPrimary:hover { background-color: #2980b9; }"
        "QPushButton#btnDanger { background-color: #e74c3c; }"
        "QPushButton#btnDanger:hover { background-color: #c0392b; }"
        "QPushButton#btnChange { background-color: #34495e; border: none; }"
        "QPushButton#btnChange:hover { background-color: #2c3e50; }"
        "QPushButton#btnCheckout { background-color: #27ae60; font-size: 18px; padding: 15px; }"
        "QPushButton#btnCheckout:hover { background-color: #2ecc71; }"
        "QWidget#rightPanel { background-color: #ecf0f1; border-left: 2px solid #bdc3c7; }"
        "QWidget#totalBox { background-color: #2c3e50; border-radius: 4px; padding: 10px; }"
    );
}