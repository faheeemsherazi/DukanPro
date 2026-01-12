#include "CustomerWidget.h"
#include "CustomerHistoryDialog.h"
#include "../../db/DatabaseManager.h"
#include "../pos/AddCustomerDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QSqlQuery>
#include <QSqlError>

CustomerWidget::CustomerWidget(QWidget *parent) : QWidget(parent) {
    setupUI();
    loadCustomers();
    applyStyles();
}

void CustomerWidget::refresh() { loadCustomers(); }

void CustomerWidget::setupUI() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(15);

    QHBoxLayout *headerLayout = new QHBoxLayout();
    QLabel *title = new QLabel("👥 Customer Management", this);
    title->setObjectName("pageTitle");

    QPushButton *btnWalkIn = new QPushButton("📜 View Walk-in History", this);
    btnWalkIn->setObjectName("btnSecondary");
    connect(btnWalkIn, &QPushButton::clicked, [=](){
        CustomerHistoryDialog dlg(0, "Walk-in Customers", this);
        dlg.exec();
    });

    QPushButton *btnAdd = new QPushButton("+ Add Customer", this);
    btnAdd->setObjectName("btnAdd");
    connect(btnAdd, &QPushButton::clicked, this, &CustomerWidget::onAddCustomer);

    headerLayout->addWidget(title);
    headerLayout->addStretch();
    headerLayout->addWidget(btnWalkIn);
    headerLayout->addWidget(btnAdd);

    m_searchBar = new QLineEdit(this);
    m_searchBar->setPlaceholderText("🔍 Search by Name or Phone...");
    connect(m_searchBar, &QLineEdit::textChanged, this, &CustomerWidget::loadCustomers);

    m_table = new QTableWidget(this);
    m_table->setColumnCount(5);
    m_table->setHorizontalHeaderLabels({"ID", "Name", "Phone", "Total Debt", "Last Payment"});
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->verticalHeader()->setVisible(false);
    m_table->setColumnHidden(0, true);
    m_table->setAlternatingRowColors(true);

    connect(m_table, &QTableWidget::cellDoubleClicked, this, [=](int row, int col){
        int id = m_table->item(row, 0)->text().toInt();
        QString name = m_table->item(row, 1)->text();
        CustomerHistoryDialog dlg(id, name, this);
        dlg.exec();
    });

    mainLayout->addLayout(headerLayout);
    mainLayout->addWidget(m_searchBar);
    mainLayout->addWidget(m_table);
}

void CustomerWidget::loadCustomers() {
    m_table->setRowCount(0);
    QString searchText = m_searchBar->text();
    QString queryStr = "SELECT id, name, phone, total_debt, last_payment_date FROM customers";
    if (!searchText.isEmpty()) queryStr += " WHERE name LIKE '%" + searchText + "%' OR phone LIKE '%" + searchText + "%'";
    queryStr += " ORDER BY name ASC";

    QSqlQuery query(queryStr);
    int row = 0;
    while(query.next()) {
        m_table->insertRow(row);
        QTableWidgetItem *itemDebt = new QTableWidgetItem("Rs. " + query.value(3).toString());
        if (query.value(3).toDouble() > 0) itemDebt->setForeground(QColor("#c0392b"));

        m_table->setItem(row, 0, new QTableWidgetItem(query.value(0).toString()));
        m_table->setItem(row, 1, new QTableWidgetItem(query.value(1).toString()));
        m_table->setItem(row, 2, new QTableWidgetItem(query.value(2).toString()));
        m_table->setItem(row, 3, itemDebt);

        // --- FIX: Handle Empty Dates ---
        QString dateStr = query.value(4).toString();
        if(dateStr.isEmpty()) dateStr = "No Payment Yet";
        m_table->setItem(row, 4, new QTableWidgetItem(dateStr));

        row++;
    }
}

void CustomerWidget::onAddCustomer() {
    AddCustomerDialog dlg(this);
    if (dlg.exec() == QDialog::Accepted) loadCustomers();
}

void CustomerWidget::applyStyles() {
    this->setStyleSheet(
        "CustomerWidget { background-color: #ecf0f1; }"
        "QLabel { color: #2c3e50; }"
        "QLabel#pageTitle { font-size: 24px; font-weight: bold; }"
        "QLineEdit { padding: 10px; border: 1px solid #bdc3c7; background: white; color: black; border-radius: 4px; }"
        "QPushButton#btnAdd { background-color: #27ae60; color: white; padding: 10px; border-radius: 5px; border: none; font-weight: bold; }"
        "QPushButton#btnSecondary { background-color: #34495e; color: white; padding: 10px; border-radius: 5px; border: none; }"
        "QTableWidget { background-color: white; alternate-background-color: #f9f9f9; color: black; border: 1px solid #bdc3c7; }"
        "QTableWidget::item { padding: 8px; border-bottom: 1px solid #ecf0f1; color: black; }"
        "QHeaderView::section { background-color: #34495e; color: white; padding: 8px; border: none; font-weight: bold; }"
    );
}