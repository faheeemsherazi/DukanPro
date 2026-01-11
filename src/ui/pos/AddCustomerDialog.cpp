#include "AddCustomerDialog.h"
#include <QMessageBox>

AddCustomerDialog::AddCustomerDialog(QWidget *parent) : QDialog(parent) {
    setWindowFlags(Qt::FramelessWindowHint | Qt::Dialog);
    setAttribute(Qt::WA_TranslucentBackground);
    setupUI();
    applyStyles();
}

void AddCustomerDialog::setupUI() {
    // Parent = this (Safe Memory)
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    // Container
    QWidget *container = new QWidget(this);
    container->setObjectName("container");

    // --- OPTIMIZATION: REMOVED SHADOW EFFECT ---

    QVBoxLayout *layout = new QVBoxLayout(container);
    layout->setSpacing(15);
    layout->setContentsMargins(25, 25, 25, 25);

    QLabel *title = new QLabel("<h3 style='color:#2c3e50; margin:0;'>Add New Customer</h3>", container);
    title->setTextFormat(Qt::RichText);
    title->setAlignment(Qt::AlignCenter);

    m_nameInput = new QLineEdit(container);
    m_nameInput->setPlaceholderText("Customer Name (Compulsory)");

    m_phoneInput = new QLineEdit(container);
    m_phoneInput->setPlaceholderText("Phone Number (Optional)");

    m_emailInput = new QLineEdit(container);
    m_emailInput->setPlaceholderText("Email Address (Optional)");

    QHBoxLayout *btnLayout = new QHBoxLayout();
    m_btnCancel = new QPushButton("Cancel", container);
    m_btnCancel->setObjectName("btnCancel");
    m_btnCancel->setCursor(Qt::PointingHandCursor);

    m_btnSave = new QPushButton("Save Customer", container);
    m_btnSave->setObjectName("btnSave");
    m_btnSave->setCursor(Qt::PointingHandCursor);

    btnLayout->addWidget(m_btnCancel);
    btnLayout->addWidget(m_btnSave);

    connect(m_btnCancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_btnSave, &QPushButton::clicked, [=]() {
        if(m_nameInput->text().trimmed().isEmpty()) {
            QMessageBox::warning(this, "Missing Info", "Customer Name is required!");
            return;
        }
        accept();
    });

    layout->addWidget(title);
    layout->addWidget(m_nameInput);
    layout->addWidget(m_phoneInput);
    layout->addWidget(m_emailInput);
    layout->addLayout(btnLayout);

    mainLayout->addWidget(container);
}

QString AddCustomerDialog::getName() const { return m_nameInput->text().trimmed(); }
QString AddCustomerDialog::getPhone() const { return m_phoneInput->text().trimmed(); }
QString AddCustomerDialog::getEmail() const { return m_emailInput->text().trimmed(); }

void AddCustomerDialog::applyStyles() {
    this->setStyleSheet(
        // Added Border instead of Shadow
        "QWidget#container { background-color: white; border-radius: 12px; border: 2px solid #bdc3c7; }"
        "QLineEdit { padding: 12px; border: 1px solid #ccc; border-radius: 6px; font-size: 14px; background: #fafafa; color: black; }"
        "QLineEdit:focus { border: 2px solid #3498db; background: white; }"
        "QPushButton { padding: 10px; border-radius: 6px; font-weight: bold; font-size: 13px; border: none; }"
        "QPushButton#btnSave { background-color: #27ae60; color: white; }"
        "QPushButton#btnSave:hover { background-color: #219150; }"
        "QPushButton#btnCancel { background-color: #e74c3c; color: white; }"
        "QPushButton#btnCancel:hover { background-color: #c0392b; }"
    );
}