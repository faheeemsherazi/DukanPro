#include "CustomerHistoryDialog.h"
#include "../../db/DatabaseManager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QSqlQuery>
#include <QSqlError>
#include <QDateTime>
#include <QDebug>

CustomerHistoryDialog::CustomerHistoryDialog(int customerId, const QString &name, QWidget *parent)
    : QDialog(parent), m_customerId(customerId), m_customerName(name) {

    // Modern Wide Window
    resize(900, 600);
    setWindowTitle("History - " + name);
    setWindowFlags(Qt::Dialog | Qt::WindowCloseButtonHint);

    setupUI();
    loadSales();
    applyStyles();
}

void CustomerHistoryDialog::setupUI() {
    QHBoxLayout *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(20);

    // --- LEFT PANEL: SALES LIST ---
    QWidget *leftPanel = new QWidget(this);
    QVBoxLayout *leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(0,0,0,0);

    QLabel *lblSales = new QLabel(QString("📅 Visit History: %1").arg(m_customerName), leftPanel);
    lblSales->setStyleSheet("font-size: 16px; font-weight: bold; color: #2c3e50; margin-bottom: 5px;");

    m_salesTable = new QTableWidget(leftPanel);
    m_salesTable->setColumnCount(5);
    m_salesTable->setHorizontalHeaderLabels({"Sale ID", "Date", "Total", "Paid", "Mode"});
    m_salesTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_salesTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_salesTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_salesTable->setAlternatingRowColors(true);
    m_salesTable->verticalHeader()->setVisible(false);
    m_salesTable->setColumnHidden(0, true); // Hide ID

    // Connect click to show details
    connect(m_salesTable, &QTableWidget::cellClicked, this, &CustomerHistoryDialog::onSaleSelected);

    leftLayout->addWidget(lblSales);
    leftLayout->addWidget(m_salesTable);

    // --- RIGHT PANEL: ITEMS DETAIL ---
    QWidget *rightPanel = new QWidget(this);
    QVBoxLayout *rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(0,0,0,0);

    QLabel *lblItems = new QLabel("🛒 Items in Selected Bill", rightPanel);
    lblItems->setStyleSheet("font-size: 16px; font-weight: bold; color: #2c3e50; margin-bottom: 5px;");

    m_itemsTable = new QTableWidget(rightPanel);
    m_itemsTable->setColumnCount(4);
    m_itemsTable->setHorizontalHeaderLabels({"Item", "Qty", "Price", "Subtotal"});
    m_itemsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_itemsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_itemsTable->setAlternatingRowColors(true);
    m_itemsTable->verticalHeader()->setVisible(false);

    rightLayout->addWidget(lblItems);
    rightLayout->addWidget(m_itemsTable);

    // Add panels to window
    mainLayout->addWidget(leftPanel, 60); // 60% width
    mainLayout->addWidget(rightPanel, 40); // 40% width
}

void CustomerHistoryDialog::loadSales() {
    m_salesTable->setRowCount(0);

    QSqlQuery query;
    query.prepare("SELECT id, timestamp, total_amount, paid_amount, payment_mode FROM sales WHERE customer_id = :cid ORDER BY id DESC");
    query.bindValue(":cid", m_customerId);

    if(query.exec()) {
        int row = 0;
        while(query.next()) {
            m_salesTable->insertRow(row);

            // Format Date nicely
            QString rawDate = query.value(1).toString(); // yyyy-MM-dd HH:mm:ss
            QDateTime dt = QDateTime::fromString(rawDate, "yyyy-MM-dd HH:mm:ss");
            QString prettyDate = dt.toString("dd MMM - hh:mm AP");

            m_salesTable->setItem(row, 0, new QTableWidgetItem(query.value(0).toString())); // ID
            m_salesTable->setItem(row, 1, new QTableWidgetItem(prettyDate));
            m_salesTable->setItem(row, 2, new QTableWidgetItem("Rs. " + query.value(2).toString()));
            m_salesTable->setItem(row, 3, new QTableWidgetItem("Rs. " + query.value(3).toString()));
            m_salesTable->setItem(row, 4, new QTableWidgetItem(query.value(4).toString()));

            row++;
        }
    }
}

void CustomerHistoryDialog::onSaleSelected(int row, int col) {
    Q_UNUSED(col);
    m_itemsTable->setRowCount(0);

    // Get Sale ID from hidden column 0
    int saleId = m_salesTable->item(row, 0)->text().toInt();

    QSqlQuery query;
    query.prepare("SELECT product_name, qty, price, subtotal FROM sale_items WHERE sale_id = :sid");
    query.bindValue(":sid", saleId);

    if(query.exec()) {
        int r = 0;
        while(query.next()) {
            m_itemsTable->insertRow(r);
            m_itemsTable->setItem(r, 0, new QTableWidgetItem(query.value(0).toString()));
            m_itemsTable->setItem(r, 1, new QTableWidgetItem(query.value(1).toString()));
            m_itemsTable->setItem(r, 2, new QTableWidgetItem(query.value(2).toString()));
            m_itemsTable->setItem(r, 3, new QTableWidgetItem(query.value(3).toString()));
            r++;
        }
    }
}

void CustomerHistoryDialog::applyStyles() {
    this->setStyleSheet(
        "QDialog { background-color: #ecf0f1; }"

        // Tables (White & Clean)
        "QTableWidget { background-color: white; border: 1px solid #bdc3c7; border-radius: 4px; color: black; alternate-background-color: #f9f9f9; }"
        "QHeaderView::section { background-color: #34495e; color: white; padding: 8px; border: none; font-weight: bold; }"

        "QTableWidget::item { padding: 5px; }"
        "QTableWidget::item:selected { background-color: #3498db; color: white; }"
    );
}