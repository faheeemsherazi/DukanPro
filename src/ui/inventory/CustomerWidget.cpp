#include "CustomerWidget.h"
#include "../pos/AddCustomerDialog.h"
#include "CustomerHistoryDialog.h"
#include "../../db/DatabaseManager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QHeaderView>
#include <QSqlQuery>
#include <QMessageBox>
#include <QInputDialog>
#include <QDialog>
#include <QLabel>
#include <QDoubleSpinBox>
#include <QDialogButtonBox>
#include <QDebug>
#include <QSqlError>

CustomerWidget::CustomerWidget(QWidget *parent) : QWidget(parent) {
    setupUI();
    loadCustomers();
}

// --- HELPER: SAFE MESSAGE BOX ---
void showSafeWarning(QWidget *parent, QString title, QString text) {
    QMessageBox msg(parent);
    msg.setWindowTitle(title);
    msg.setText(text);
    msg.setIcon(QMessageBox::Warning);
    msg.setStyleSheet(R"(
        QMessageBox { background-color: #f0f3f5; }
        QLabel { color: #2c3e50; min-width: 350px; font-size: 13px; }
        QPushButton { color: white; background-color: #34495e; padding: 6px 20px; border-radius: 4px; font-weight: bold; }
        QPushButton:hover { background-color: #2c3e50; }
    )");
    msg.exec();
}

void CustomerWidget::setupUI() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(15);

    // --- TOP BAR ---
    QHBoxLayout *topLayout = new QHBoxLayout;

    m_searchBar = new QLineEdit(this);
    m_searchBar->setPlaceholderText("🔍 Search Customer...");
    m_searchBar->setFixedHeight(40);
    m_searchBar->setStyleSheet("QLineEdit { border: 1px solid #bdc3c7; border-radius: 4px; padding: 5px 10px; background: white; color: #2c3e50; font-size: 14px; }");
    connect(m_searchBar, &QLineEdit::textChanged, this, &CustomerWidget::onSearchCustomer);

    QString btnStyle = "QPushButton { background-color: #34495e; color: white; border-radius: 4px; font-weight: bold; padding: 5px; } QPushButton:hover { background-color: #2c3e50; }";
    QString btnGreenStyle = "QPushButton { background-color: #27ae60; color: white; border-radius: 4px; font-weight: bold; padding: 5px; } QPushButton:hover { background-color: #219150; }";
    QString btnBlueStyle = "QPushButton { background-color: #2980b9; color: white; border-radius: 4px; font-weight: bold; padding: 5px; } QPushButton:hover { background-color: #1c6ea4; }";

    QPushButton *btnHistory = new QPushButton("📜 View History", this);
    btnHistory->setFixedSize(180, 40);
    btnHistory->setCursor(Qt::PointingHandCursor);
    btnHistory->setStyleSheet(btnStyle);
    connect(btnHistory, &QPushButton::clicked, this, &CustomerWidget::onViewHistory);

    QPushButton *btnPayment = new QPushButton("💰 Receive Payment", this);
    btnPayment->setFixedSize(180, 40);
    btnPayment->setCursor(Qt::PointingHandCursor);
    btnPayment->setStyleSheet(btnBlueStyle);
    connect(btnPayment, &QPushButton::clicked, this, &CustomerWidget::onReceivePayment);

    QPushButton *btnAdd = new QPushButton("➕ Add Customer", this);
    btnAdd->setFixedSize(160, 40);
    btnAdd->setCursor(Qt::PointingHandCursor);
    btnAdd->setStyleSheet(btnGreenStyle);
    connect(btnAdd, &QPushButton::clicked, this, &CustomerWidget::onAddCustomer);

    topLayout->addWidget(m_searchBar);
    topLayout->addWidget(btnHistory);
    topLayout->addWidget(btnPayment);
    topLayout->addWidget(btnAdd);

    // --- TABLE ---
    m_table = new QTableWidget(this);
    m_table->setColumnCount(5);
    m_table->setHorizontalHeaderLabels({"ID", "Name", "Phone", "Total Debt", "Last Payment"});
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->verticalHeader()->setVisible(false);
    m_table->hideColumn(0);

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

    mainLayout->addLayout(topLayout);
    mainLayout->addWidget(m_table);
}

void CustomerWidget::loadCustomers(const QString &filter) {
    m_table->setRowCount(0);
    QString qStr = "SELECT id, name, phone, total_debt, last_payment_date FROM customers";
    QSqlQuery q;
    q.prepare(qStr + " WHERE name LIKE ? OR phone LIKE ? ORDER BY rowid DESC");
    q.addBindValue("%"+filter+"%");
    q.addBindValue("%"+filter+"%");
    if (!q.exec()) return;

    int row = 0;
    while(q.next()) {
        m_table->insertRow(row);
        m_table->setItem(row, 0, new QTableWidgetItem(q.value(0).toString()));
        m_table->setItem(row, 1, new QTableWidgetItem(q.value(1).toString()));
        m_table->setItem(row, 2, new QTableWidgetItem(q.value(2).toString()));

        double debt = q.value(3).toDouble();
        QTableWidgetItem *debtItem = new QTableWidgetItem("Rs. " + QString::number(debt));
        debtItem->setTextAlignment(Qt::AlignCenter);

        if (debt > 0) {
            debtItem->setForeground(QBrush(QColor("#c0392b")));
            debtItem->setFont(QFont("Segoe UI", 10, QFont::Bold));
        } else {
            debtItem->setForeground(QBrush(QColor("#2c3e50")));
        }
        m_table->setItem(row, 3, debtItem);

        QString date = q.value(4).toString();
        if(date.isEmpty()) date = "-";
        m_table->setItem(row, 4, new QTableWidgetItem(date));
        row++;
    }
}

void CustomerWidget::onAddCustomer() {
    AddCustomerDialog dlg(this);
    if (dlg.exec() == QDialog::Accepted) {
        loadCustomers();
    }
}

void CustomerWidget::onSearchCustomer(const QString &text) {
    loadCustomers(text);
}

void CustomerWidget::onViewHistory() {
    int row = m_table->currentRow();
    if (row < 0) {
        showSafeWarning(this, "Select Customer", "Please select a customer first to view their history.");
        return;
    }

    int id = m_table->item(row, 0)->text().toInt();
    QString name = m_table->item(row, 1)->text();

    CustomerHistoryDialog dlg(id, name, this);
    dlg.exec();
}

// --- NEW PROFESSIONAL DIALOG LOGIC ---
void CustomerWidget::onReceivePayment() {
    int row = m_table->currentRow();
    if (row < 0) {
        showSafeWarning(this, "Select Customer", "Please select a customer first to receive payment.");
        return;
    }

    int custId = m_table->item(row, 0)->text().toInt();
    QString name = m_table->item(row, 1)->text();
    double currentDebt = m_table->item(row, 3)->text().remove("Rs. ").toDouble();

    // 1. Create CUSTOM Dialog (No more ugly system popup)
    QDialog dlg(this);
    dlg.setWindowTitle("Receive Payment");
    dlg.setFixedSize(400, 300);
    dlg.setStyleSheet("background-color: white;");

    QVBoxLayout *layout = new QVBoxLayout(&dlg);
    layout->setSpacing(15);
    layout->setContentsMargins(30, 30, 30, 30);

    // Title
    QLabel *lblTitle = new QLabel("Receiving Cash", &dlg);
    lblTitle->setStyleSheet("font-size: 18px; font-weight: bold; color: #2c3e50;");
    lblTitle->setAlignment(Qt::AlignCenter);
    layout->addWidget(lblTitle);

    // Customer Name & Debt
    QLabel *lblInfo = new QLabel(QString("Customer: <b>%1</b><br>Current Debt: <span style='color:red;'>Rs. %2</span>").arg(name).arg(currentDebt), &dlg);
    lblInfo->setStyleSheet("font-size: 14px; color: #555;");
    lblInfo->setAlignment(Qt::AlignCenter);
    layout->addWidget(lblInfo);

    // Input Field
    QLabel *lblEnter = new QLabel("Enter Amount:", &dlg);
    lblEnter->setStyleSheet("font-weight: bold; color: #34495e;");
    layout->addWidget(lblEnter);

    QDoubleSpinBox *spinAmount = new QDoubleSpinBox(&dlg);
    spinAmount->setRange(0, 1000000);
    spinAmount->setPrefix("Rs. ");
    spinAmount->setValue(0);
    spinAmount->setFixedHeight(40);
    spinAmount->setStyleSheet("QDoubleSpinBox { border: 2px solid #3498db; border-radius: 5px; font-size: 16px; padding: 5px; }");
    layout->addWidget(spinAmount);

    // Buttons
    QHBoxLayout *btnLayout = new QHBoxLayout;
    QPushButton *btnCancel = new QPushButton("Cancel", &dlg);
    btnCancel->setStyleSheet("background-color: #95a5a6; color: white; padding: 8px; border-radius: 4px;");
    connect(btnCancel, &QPushButton::clicked, &dlg, &QDialog::reject);

    QPushButton *btnConfirm = new QPushButton("Confirm Payment", &dlg);
    btnConfirm->setStyleSheet("background-color: #27ae60; color: white; padding: 8px; border-radius: 4px; font-weight: bold;");
    connect(btnConfirm, &QPushButton::clicked, &dlg, &QDialog::accept);

    btnLayout->addWidget(btnCancel);
    btnLayout->addWidget(btnConfirm);
    layout->addLayout(btnLayout);

    // Show Dialog
    if (dlg.exec() == QDialog::Accepted) {
        double amount = spinAmount->value();
        if (amount > 0) {
            auto db=QSqlDatabase::database();
            if (!db.transaction()) return;

            // A. Update Debt
            QSqlQuery qUpdate;
            qUpdate.prepare("UPDATE customers SET total_debt = total_debt - :amt, last_payment_date = datetime('now') WHERE id = :id AND total_debt >= :amt");
            qUpdate.bindValue(":amt", amount);
            qUpdate.bindValue(":id", custId);


            // B. Add to Ledger (Marked as Debt Payment)
            QSqlQuery qLedger;
            qLedger.prepare("INSERT INTO sales (timestamp, customer_id, total_amount, paid_amount, payment_mode) VALUES (datetime('now'), :id, 0, :amt, 'Debt Payment')");
            qLedger.bindValue(":id", custId);
            qLedger.bindValue(":amt", amount);


            if (!qUpdate.exec() || qUpdate.numRowsAffected()!=1 || !qLedger.exec() || !db.commit()) {
                db.rollback();
                QMessageBox::warning(this,"Payment failed","Refresh the customer balance and try again.");
                return;
            }
            loadCustomers();

            // Success Popup
            QMessageBox msg(this);
            msg.setWindowTitle("Success");
            msg.setText("Payment Received Successfully!");
            msg.setIcon(QMessageBox::Information);
            msg.setStyleSheet("QMessageBox { background-color: #f0f3f5; } QLabel { color: #2c3e50; } QPushButton { background-color: #27ae60; color: white; padding: 5px 15px; }");
            msg.exec();
        }
    }
}

void CustomerWidget::refresh() {
    loadCustomers();
}