#include "AddProductDialog.h"
#include "../../db/DatabaseManager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>
#include <QDebug>

AddProductDialog::AddProductDialog(QWidget *parent, int productId)
    : QDialog(parent), m_productId(productId) {

    // Check if we are Adding or Editing
    if (m_productId != -1) {
        m_editMode = true;
        setWindowTitle("Edit Product Details");
    } else {
        m_editMode = false;
        setWindowTitle("Add New Product");
    }

    resize(450, 500);
    setupUI();

    // If Editing, automatically fill the fields
    if (m_editMode) {
        loadProductData();
    }
}

void AddProductDialog::setupUI() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(15);
    mainLayout->setContentsMargins(30, 30, 30, 30);

    // Dynamic Header Title
    QString titleText = m_editMode ? "Update Product Details" : "Add New Product";
    QLabel *header = new QLabel(titleText, this);
    header->setStyleSheet("font-size: 20px; font-weight: bold; color: #2c3e50; margin-bottom: 10px;");
    header->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(header);

    // Input Styles
    QString inputStyle = "QLineEdit, QSpinBox, QDoubleSpinBox { border: 1px solid #bdc3c7; border-radius: 4px; padding: 8px; font-size: 14px; } QLineEdit:focus { border: 2px solid #3498db; }";

    // Barcode
    mainLayout->addWidget(new QLabel("Barcode:"));
    m_barcodeEdit = new QLineEdit(this);
    m_barcodeEdit->setPlaceholderText("Scan or type barcode...");
    m_barcodeEdit->setStyleSheet(inputStyle);
    mainLayout->addWidget(m_barcodeEdit);

    // Name
    mainLayout->addWidget(new QLabel("Product Name:"));
    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setPlaceholderText("e.g. Milk, Pepsi, Bread");
    m_nameEdit->setStyleSheet(inputStyle);
    mainLayout->addWidget(m_nameEdit);

    // Cost (Buy Price)
    mainLayout->addWidget(new QLabel("Cost (Buying Price):"));
    m_buyPriceEdit = new QDoubleSpinBox(this);
    m_buyPriceEdit->setRange(0, 1000000);
    m_buyPriceEdit->setPrefix("Rs. ");
    m_buyPriceEdit->setStyleSheet(inputStyle);
    mainLayout->addWidget(m_buyPriceEdit);

    // Price (Sell Price)
    mainLayout->addWidget(new QLabel("Price (Selling Price):"));
    m_sellPriceEdit = new QDoubleSpinBox(this);
    m_sellPriceEdit->setRange(0, 1000000);
    m_sellPriceEdit->setPrefix("Rs. ");
    m_sellPriceEdit->setStyleSheet(inputStyle);
    mainLayout->addWidget(m_sellPriceEdit);

    // Stock
    mainLayout->addWidget(new QLabel("Stock Quantity:"));
    m_stockEdit = new QSpinBox(this);
    m_stockEdit->setRange(0, 100000);
    m_stockEdit->setStyleSheet(inputStyle);
    mainLayout->addWidget(m_stockEdit);

    // Buttons
    QHBoxLayout *btnLayout = new QHBoxLayout;

    QPushButton *btnCancel = new QPushButton("Cancel", this);
    btnCancel->setCursor(Qt::PointingHandCursor);
    btnCancel->setStyleSheet("background-color: #95a5a6; color: white; padding: 10px; border-radius: 4px; font-weight: bold;");
    connect(btnCancel, &QPushButton::clicked, this, &QDialog::reject);

    QPushButton *btnSave = new QPushButton(m_editMode ? "Update Changes" : "Save Product", this);
    btnSave->setCursor(Qt::PointingHandCursor);
    btnSave->setStyleSheet("background-color: #27ae60; color: white; padding: 10px; border-radius: 4px; font-weight: bold;");
    connect(btnSave, &QPushButton::clicked, this, &AddProductDialog::onSave);

    btnLayout->addWidget(btnCancel);
    btnLayout->addWidget(btnSave);
    mainLayout->addLayout(btnLayout);
}

void AddProductDialog::loadProductData() {
    QSqlQuery q;
    q.prepare("SELECT barcode, name, buy_price, sell_price, stock_qty FROM products WHERE id = :id");
    q.bindValue(":id", m_productId);

    if (q.exec() && q.next()) {
        m_barcodeEdit->setText(q.value(0).toString());
        m_nameEdit->setText(q.value(1).toString());
        m_buyPriceEdit->setValue(q.value(2).toDouble());
        m_sellPriceEdit->setValue(q.value(3).toDouble());
        m_stockEdit->setValue(q.value(4).toInt());
    } else {
        QMessageBox::warning(this, "Error", "Could not load product details.");
        close();
    }
}

void AddProductDialog::onSave() {
    QString barcode = m_barcodeEdit->text();
    QString name = m_nameEdit->text();
    double buy = m_buyPriceEdit->value();
    double sell = m_sellPriceEdit->value();
    int stock = m_stockEdit->value();

    if (name.isEmpty()) {
        QMessageBox::warning(this, "Input Error", "Product Name is required.");
        return;
    }

    QSqlQuery q;
    bool success = false;

    if (m_editMode) {
        // --- UPDATE EXISTING PRODUCT ---
        q.prepare("UPDATE products SET barcode=:b, name=:n, buy_price=:buy, sell_price=:sell, stock_qty=:s WHERE id=:id");
        q.bindValue(":b", barcode);
        q.bindValue(":n", name);
        q.bindValue(":buy", buy);
        q.bindValue(":sell", sell);
        q.bindValue(":s", stock);
        q.bindValue(":id", m_productId);
    } else {
        // --- ADD NEW PRODUCT ---
        q.prepare("INSERT INTO products (barcode, name, buy_price, sell_price, stock_qty) VALUES (:b, :n, :buy, :sell, :s)");
        q.bindValue(":b", barcode);
        q.bindValue(":n", name);
        q.bindValue(":buy", buy);
        q.bindValue(":sell", sell);
        q.bindValue(":s", stock);
    }

    if (q.exec()) {
        accept(); // Closes the dialog and returns "Accepted"
    } else {
        QMessageBox::critical(this, "Database Error", "Failed to save product:\n" + q.lastError().text());
    }
}