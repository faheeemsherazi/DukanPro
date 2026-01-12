#include "AddCustomerDialog.h"
#include "../../db/DatabaseManager.h"
#include <QVBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QMessageBox>
#include <QSqlQuery>
#include <QSqlError>

AddCustomerDialog::AddCustomerDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle("Add New Customer");
    setFixedSize(350, 320);
    setupUI();
}

void AddCustomerDialog::setupUI() {
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setSpacing(15);
    layout->setContentsMargins(20, 20, 20, 20);

    auto createInput = [&](QString label, QString placeholder) -> QLineEdit* {
        QLabel *lbl = new QLabel(label, this);
        lbl->setStyleSheet("font-weight: bold; color: #2c3e50;");
        layout->addWidget(lbl);
        QLineEdit *edit = new QLineEdit(this);
        edit->setPlaceholderText(placeholder);
        edit->setStyleSheet("padding: 8px; border: 1px solid #bdc3c7; border-radius: 4px; background: white; color: black;");
        layout->addWidget(edit);
        return edit;
    };

    m_nameEdit = createInput("Customer Name *", "Enter Full Name");
    m_phoneEdit = createInput("Phone Number", "0300-1234567");
    m_emailEdit = createInput("Email Address (Optional)", "ali@example.com");

    QHBoxLayout *btnLayout = new QHBoxLayout;
    QPushButton *btnCancel = new QPushButton("Cancel", this);
    QPushButton *btnSave = new QPushButton("Save Customer", this);

    btnCancel->setStyleSheet("background-color: #e74c3c; color: white; padding: 10px; border-radius: 4px; border: none; font-weight: bold;");
    btnSave->setStyleSheet("background-color: #27ae60; color: white; padding: 10px; border-radius: 4px; border: none; font-weight: bold;");

    connect(btnCancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(btnSave, &QPushButton::clicked, this, &AddCustomerDialog::onSave);

    btnLayout->addWidget(btnCancel);
    btnLayout->addWidget(btnSave);
    layout->addStretch();
    layout->addLayout(btnLayout);
}

void AddCustomerDialog::onSave() {
    QString name = m_nameEdit->text().trimmed();
    QString phone = m_phoneEdit->text().trimmed();
    QString email = m_emailEdit->text().trimmed();

    if (name.isEmpty()) {
        QMessageBox::warning(this, "Validation Error", "Name is required!");
        return;
    }

    QSqlQuery q;
    // --- FIX: We insert NULL for last_payment_date ---
    q.prepare("INSERT INTO customers (name, phone, email, total_debt, last_payment_date) VALUES (:n, :p, :e, 0, NULL)");
    q.bindValue(":n", name);
    q.bindValue(":p", phone);
    q.bindValue(":e", email);

    if (q.exec()) {
        QMessageBox::information(this, "Success", "Customer Added!");
        accept();
    } else {
        QMessageBox::critical(this, "Error", "Failed: " + q.lastError().text());
    }
}