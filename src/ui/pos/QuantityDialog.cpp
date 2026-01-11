#include "QuantityDialog.h"

QuantityDialog::QuantityDialog(const QString &productName, double price, int maxStock, QWidget *parent)
    : QDialog(parent) {

    // 1. Setup Window (Frameless)
    setWindowFlags(Qt::FramelessWindowHint | Qt::Dialog);
    setAttribute(Qt::WA_TranslucentBackground);

    setupUI(productName, price);
    applyStyles();

    // Set Max Limit
    m_qtyInput->setMaximum(maxStock);
}

void QuantityDialog::setupUI(const QString &productName, double price) {
    // Parent = this (Auto Delete)
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    // Main Container
    QWidget *container = new QWidget(this);
    container->setObjectName("container");

    // --- OPTIMIZATION: REMOVED SHADOW EFFECT ---
    // This prevents the laptop from hanging

    QVBoxLayout *containerLayout = new QVBoxLayout(container);
    containerLayout->setSpacing(15);
    containerLayout->setContentsMargins(25, 25, 25, 25);

    // HTML Title
    QLabel *lblTitle = new QLabel(QString(
        "<h3 style='color:#2c3e50; margin:0;'>Enter Quantity</h3>"
        "<p style='color:#7f8c8d; font-size:14px; margin:0;'>%1 <br><b>(Rs. %2)</b></p>"
    ).arg(productName).arg(price), container);
    lblTitle->setTextFormat(Qt::RichText);
    lblTitle->setAlignment(Qt::AlignCenter);

    // Big Spin Box
    m_qtyInput = new QSpinBox(container);
    m_qtyInput->setMinimum(1);
    m_qtyInput->setValue(1);
    m_qtyInput->setAlignment(Qt::AlignCenter);
    m_qtyInput->setFixedHeight(50);

    // Buttons
    QHBoxLayout *btnLayout = new QHBoxLayout();
    m_btnCancel = new QPushButton("Cancel", container);
    m_btnCancel->setObjectName("btnCancel");
    m_btnCancel->setCursor(Qt::PointingHandCursor);

    m_btnConfirm = new QPushButton("Confirm", container);
    m_btnConfirm->setObjectName("btnConfirm");
    m_btnConfirm->setCursor(Qt::PointingHandCursor);

    btnLayout->addWidget(m_btnCancel);
    btnLayout->addWidget(m_btnConfirm);

    connect(m_btnCancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_btnConfirm, &QPushButton::clicked, this, &QDialog::accept);

    containerLayout->addWidget(lblTitle);
    containerLayout->addWidget(m_qtyInput);
    containerLayout->addLayout(btnLayout);

    mainLayout->addWidget(container);
}

int QuantityDialog::getQuantity() const {
    return m_qtyInput->value();
}

void QuantityDialog::applyStyles() {
    this->setStyleSheet(
        // Added border since we removed the shadow
        "QWidget#container { background-color: white; border-radius: 12px; border: 2px solid #bdc3c7; }"

        "QSpinBox { font-size: 22px; font-weight: bold; border: 2px solid #3498db; border-radius: 6px; background-color: #fdfdfd; color: #2c3e50; }"
        "QSpinBox::up-button, QSpinBox::down-button { width: 40px; }"

        "QPushButton { padding: 10px; border-radius: 6px; font-weight: bold; font-size: 14px; border: none; }"
        "QPushButton#btnConfirm { background-color: #27ae60; color: white; }"
        "QPushButton#btnConfirm:hover { background-color: #219150; }"
        "QPushButton#btnCancel { background-color: #e74c3c; color: white; }"
        "QPushButton#btnCancel:hover { background-color: #c0392b; }"
    );
}