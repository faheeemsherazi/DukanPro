#include "CustomerWidget.h"
#include "CustomerHistoryDialog.h" // <--- Include the new History Dialog
#include "../../db/DatabaseManager.h"
#include "../pos/AddCustomerDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>
#include <QDebug>

CustomerWidget::CustomerWidget(QWidget *parent) : QWidget(parent) {
    setupUI();
    loadCustomers();
    applyStyles();
}

void CustomerWidget::refresh() {
    loadCustomers();
}

void CustomerWidget::setupUI() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(25, 25, 25, 25);
    mainLayout->setSpacing(20);

    // --- Header ---
    QHBoxLayout *headerLayout = new QHBoxLayout();
    QLabel *title = new QLabel("Customer & Udhaar Management", this);
    title->setObjectName("pageTitle");

    // NEW: Walk-in History Button
    QPushButton *btnWalkIn = new QPushButton("📜 View Walk-in History", this);
    btnWalkIn->setObjectName("btnSecondary");
    btnWalkIn->setCursor(Qt::PointingHandCursor);
    connect(btnWalkIn, &QPushButton::clicked, [=](){
        // ID 0 is reserved for Walk-in Customers
        CustomerHistoryDialog dlg(0, "Walk-in Customers", this);
        dlg.exec();
    });

    m_btnAdd = new QPushButton("+ Add New Customer", this);
    m_btnAdd->setObjectName("btnAdd");
    m_btnAdd->setCursor(Qt::PointingHandCursor);
    connect(m_btnAdd, &QPushButton::clicked, this, &CustomerWidget::onAddCustomer);

    headerLayout->addWidget(title);
    headerLayout->addStretch();
    headerLayout->addWidget(btnWalkIn); // Add Walk-in Button
    headerLayout->addWidget(m_btnAdd);

    // --- Search ---
    m_searchBar = new QLineEdit(this);
    m_searchBar->setPlaceholderText("🔍 Search by Name or Phone...");
    m_searchBar->setObjectName("searchBar");
    connect(m_searchBar, &QLineEdit::textChanged, this, &CustomerWidget::loadCustomers);

    // --- Table ---
    m_table = new QTableWidget(this);
    m_table->setColumnCount(5);
    m_table->setHorizontalHeaderLabels({"ID", "Name", "Phone", "Total Debt", "Last Payment"});
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setFocusPolicy(Qt::NoFocus);
    m_table->setAlternatingRowColors(true);
    m_table->verticalHeader()->setVisible(false);
    m_table->setColumnHidden(0, true);

    // NEW: Double Click to View History
    connect(m_table, &QTableWidget::cellDoubleClicked, this, [=](int row, int col){
        int id = m_table->item(row, 0)->text().toInt();
        QString name = m_table->item(row, 1)->text();

        CustomerHistoryDialog dlg(id, name, this);
        dlg.exec();
    });

    // Helper Label
    QLabel *lblHint = new QLabel("💡 Hint: Double-click a customer to view their full purchase history.", this);
    lblHint->setStyleSheet("color: #7f8c8d; font-style: italic; margin-top: 5px;");

    mainLayout->addLayout(headerLayout);
    mainLayout->addWidget(m_searchBar);
    mainLayout->addWidget(m_table);
    mainLayout->addWidget(lblHint);
}

void CustomerWidget::loadCustomers() {
    m_table->setRowCount(0);
    QString searchText = m_searchBar->text();

    QString queryStr = "SELECT id, name, phone, total_debt, last_payment_date FROM customers";
    if (!searchText.isEmpty()) {
        queryStr += " WHERE name LIKE '%" + searchText + "%' OR phone LIKE '%" + searchText + "%'";
    }
    queryStr += " ORDER BY name ASC";

    QSqlQuery query(queryStr);
    int row = 0;
    while(query.next()) {
        m_table->insertRow(row);

        double debt = query.value(3).toDouble();
        QTableWidgetItem *itemDebt = new QTableWidgetItem("Rs. " + QString::number(debt));
        itemDebt->setTextAlignment(Qt::AlignCenter);

        if (debt > 0) {
            itemDebt->setForeground(QColor("#c0392b"));
            itemDebt->setFont(QFont("Arial", 10, QFont::Bold));
        } else {
            itemDebt->setForeground(QColor("#27ae60"));
        }

        auto createItem = [](QString text) {
            QTableWidgetItem *item = new QTableWidgetItem(text);
            item->setTextAlignment(Qt::AlignCenter);
            return item;
        };

        m_table->setItem(row, 0, createItem(query.value(0).toString()));
        m_table->setItem(row, 1, createItem(query.value(1).toString()));
        m_table->setItem(row, 2, createItem(query.value(2).toString()));
        m_table->setItem(row, 3, itemDebt);
        m_table->setItem(row, 4, createItem(query.value(4).toString()));

        row++;
    }
}

void CustomerWidget::onAddCustomer() {
    AddCustomerDialog dlg(this);
    if (dlg.exec() == QDialog::Accepted) {
        QSqlQuery query;
        query.prepare("INSERT INTO customers (name, phone, email, total_debt) VALUES (:n, :p, :e, 0)");
        query.bindValue(":n", dlg.getName());
        query.bindValue(":p", dlg.getPhone());
        query.bindValue(":e", dlg.getEmail());

        if (query.exec()) {
            loadCustomers();
            QMessageBox::information(this, "Success", "Customer Added Successfully");
        }
    }
}

void CustomerWidget::applyStyles() {
    this->setStyleSheet(
        "QWidget { background-color: #ecf0f1; }"
        "QLabel { color: #2c3e50; }"
        "QLabel#pageTitle { font-size: 26px; font-weight: bold; margin-bottom: 10px; }"

        "QLineEdit#searchBar { padding: 12px; border: 1px solid #bdc3c7; border-radius: 6px; font-size: 14px; background: white; color: black; margin-bottom: 10px; }"
        "QLineEdit#searchBar:focus { border: 2px solid #3498db; }"

        "QPushButton#btnAdd { background-color: #27ae60; color: white; padding: 12px 20px; border-radius: 6px; font-weight: bold; font-size: 14px; border: none; }"
        "QPushButton#btnAdd:hover { background-color: #219150; }"

        "QPushButton#btnSecondary { background-color: #34495e; color: white; padding: 12px 20px; border-radius: 6px; font-weight: bold; font-size: 14px; border: none; margin-right: 10px; }"
        "QPushButton#btnSecondary:hover { background-color: #2c3e50; }"

        // TABLE STYLES
        "QTableWidget { "
        "   background-color: white; "
        "   alternate-background-color: #f9f9f9; "
        "   color: black; "
        "   border: 1px solid #dcdcdc; "
        "   border-radius: 8px; "
        "   font-size: 14px; "
        "   gridline-color: #ecf0f1; "
        "}"

        "QHeaderView::section { background-color: #34495e; color: white; padding: 12px; border: none; font-weight: bold; font-size: 14px; }"
        "QTableWidget::item { padding: 10px; border-bottom: 1px solid #ecf0f1; }"
        "QTableWidget::item:selected { background-color: #3498db; color: white; }"
    );
}