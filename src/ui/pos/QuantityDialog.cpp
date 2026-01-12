#include "QuantityDialog.h"
#include <QVBoxLayout>    // <--- THIS WAS MISSING
#include <QPushButton>    // <--- THIS WAS MISSING
#include <QLabel>         // <--- THIS WAS MISSING
#include <QSpinBox>

QuantityDialog::QuantityDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle("Enter Quantity");
    setFixedSize(300, 150);
    setupUI();
}

void QuantityDialog::setupUI() {
    QVBoxLayout *layout = new QVBoxLayout(this);

    m_spinBox = new QSpinBox(this);
    m_spinBox->setRange(1, 1000);
    m_spinBox->setValue(1);
    m_spinBox->setStyleSheet("font-size: 24px; height: 50px;");

    QPushButton *btnOk = new QPushButton("Confirm", this);
    btnOk->setStyleSheet("background-color: #27ae60; color: white; padding: 10px; font-weight: bold;");

    connect(btnOk, &QPushButton::clicked, this, &QDialog::accept);

    layout->addWidget(new QLabel("Enter Quantity:", this));
    layout->addWidget(m_spinBox);
    layout->addWidget(btnOk);
}

int QuantityDialog::getQuantity() const {
    return m_spinBox->value();
}