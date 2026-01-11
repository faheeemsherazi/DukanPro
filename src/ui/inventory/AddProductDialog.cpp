#include "AddProductDialog.h"
#include "../../db/DatabaseManager.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>
#include <QFormLayout>

AddProductDialog::AddProductDialog(QWidget *parent) : QDialog(parent) {
    this->setWindowTitle("Product Details");
    this->setFixedSize(400, 500);
    setupUI();
    applyStyles();
}

void AddProductDialog::setupUI() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(20);
    mainLayout->setContentsMargins(30, 30, 30, 30);

    m_titleLabel = new QLabel("Add New Product");
    m_titleLabel->setAlignment(Qt::AlignCenter);
    m_titleLabel->setObjectName("formTitle");

    QFormLayout *form = new QFormLayout();
    form->setSpacing(15);

    m_nameInput = new QLineEdit(this);
    m_nameInput->setPlaceholderText("e.g. Milk");

    m_barcodeInput = new QLineEdit(this);
    m_barcodeInput->setPlaceholderText("Barcode");

    m_costInput = new QDoubleSpinBox(this);
    m_costInput->setRange(0, 1000000);
    m_costInput->setPrefix("Rs. ");

    m_priceInput = new QDoubleSpinBox(this);
    m_priceInput->setRange(0, 1000000);
    m_priceInput->setPrefix("Rs. ");

    m_stockInput = new QSpinBox(this);
    m_stockInput->setRange(0, 10000);

    form->addRow("Name:", m_nameInput);
    form->addRow("Barcode:", m_barcodeInput);
    form->addRow("Cost:", m_costInput);
    form->addRow("Price:", m_priceInput);
    form->addRow("Stock:", m_stockInput);

    QHBoxLayout *btnLayout = new QHBoxLayout();
    m_btnSave = new QPushButton("Save Product", this);
    m_btnCancel = new QPushButton("Cancel", this);
    m_btnCancel->setObjectName("btnCancel");

    connect(m_btnSave, &QPushButton::clicked, this, &AddProductDialog::onSaveClicked);
    connect(m_btnCancel, &QPushButton::clicked, this, &QDialog::reject);

    btnLayout->addWidget(m_btnCancel);
    btnLayout->addWidget(m_btnSave);

    mainLayout->addWidget(m_titleLabel);
    mainLayout->addLayout(form);
    mainLayout->addLayout(btnLayout);
}

void AddProductDialog::loadData(int id, const QString &name, const QString &barcode, double cost, double price, int stock) {
    m_editProductId = id;
    m_nameInput->setText(name);
    m_barcodeInput->setText(barcode);
    m_costInput->setValue(cost);
    m_priceInput->setValue(price);
    m_stockInput->setValue(stock);
    m_titleLabel->setText("Edit Product");
    m_btnSave->setText("Update Product");
}

void AddProductDialog::onSaveClicked() {
    QString name = m_nameInput->text().trimmed();
    QString barcode = m_barcodeInput->text().trimmed();
    double cost = m_costInput->value();
    double price = m_priceInput->value();
    int stock = m_stockInput->value();

    if (name.isEmpty() || barcode.isEmpty()) {
        QMessageBox::warning(this, "Missing Info", "Name and Barcode required.");
        return;
    }

    QSqlQuery query;
    if (m_editProductId == -1) {
        query.prepare("INSERT INTO products (name, barcode, cost_price, sell_price, stock_qty) VALUES (:n, :b, :c, :s, :q)");
    } else {
        query.prepare("UPDATE products SET name=:n, barcode=:b, cost_price=:c, sell_price=:s, stock_qty=:q WHERE id=:id");
        query.bindValue(":id", m_editProductId);
    }
    query.bindValue(":n", name);
    query.bindValue(":b", barcode);
    query.bindValue(":c", cost);
    query.bindValue(":s", price);
    query.bindValue(":q", stock);

    if (query.exec()) {
        accept();
    } else {
        QMessageBox::critical(this, "Error", query.lastError().text());
    }
}

void AddProductDialog::applyStyles() {
    this->setStyleSheet(
        "QDialog { background-color: white; }"
        "QLabel { color: #333; font-weight: bold; }"
        "QLineEdit, QSpinBox, QDoubleSpinBox { padding: 8px; border: 1px solid #ccc; border-radius: 4px; }"
        "QPushButton { background-color: #27ae60; color: white; padding: 8px; border-radius: 4px; }"
        "QPushButton#btnCancel { background-color: #c0392b; }"
    );
}