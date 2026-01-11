#include "InventoryWidget.h"
#include "AddProductDialog.h" // <--- This MUST connect to the file above
#include "../../db/DatabaseManager.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>
#include <QLabel>
#include <QHeaderView>
#include <QPushButton>

InventoryWidget::InventoryWidget(QWidget *parent) : QWidget(parent) {
    setupUI();
    applyStyles();
    loadData();
}

void InventoryWidget::setupUI() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(15);

    // 1. Top Bar
    QHBoxLayout *topLayout = new QHBoxLayout();

    QLabel *title = new QLabel("Inventory Management");
    title->setObjectName("pageTitle");

    m_searchInput = new QLineEdit(this);
    m_searchInput->setPlaceholderText("Search by Name or Barcode...");
    m_searchInput->setFixedWidth(300);
    connect(m_searchInput, &QLineEdit::textChanged, this, &InventoryWidget::onSearchChanged);

    m_btnAdd = new QPushButton("+ Add Product", this);
    m_btnAdd->setCursor(Qt::PointingHandCursor);
    m_btnAdd->setFixedWidth(150);
    connect(m_btnAdd, &QPushButton::clicked, this, &InventoryWidget::onAddClicked);

    topLayout->addWidget(title);
    topLayout->addStretch();
    topLayout->addWidget(m_searchInput);
    topLayout->addWidget(m_btnAdd);

    // 2. Table Setup
    m_table = new QTableWidget(this);
    m_table->setColumnCount(6);
    m_table->setHorizontalHeaderLabels({"ID", "Barcode", "Product Name", "Cost", "Price", "Stock"});

    m_table->verticalHeader()->setVisible(true);
    m_table->verticalHeader()->setFixedWidth(50);
    m_table->verticalHeader()->setDefaultAlignment(Qt::AlignCenter);
    m_table->verticalHeader()->setDefaultSectionSize(45);

    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->horizontalHeader()->setDefaultAlignment(Qt::AlignCenter);
    m_table->horizontalHeader()->setFixedHeight(45);

    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setFocusPolicy(Qt::NoFocus);
    m_table->setColumnHidden(0, true);

    // 3. Bottom Actions
    QHBoxLayout *bottomLayout = new QHBoxLayout();
    m_btnEdit = new QPushButton("Edit Selected", this);
    m_btnEdit->setCursor(Qt::PointingHandCursor);

    m_btnDelete = new QPushButton("Delete Selected", this);
    m_btnDelete->setCursor(Qt::PointingHandCursor);
    m_btnDelete->setObjectName("btnDelete");

    connect(m_btnEdit, &QPushButton::clicked, this, &InventoryWidget::onEditClicked);
    connect(m_btnDelete, &QPushButton::clicked, this, &InventoryWidget::onDeleteClicked);

    bottomLayout->addStretch();
    bottomLayout->addWidget(m_btnEdit);
    bottomLayout->addWidget(m_btnDelete);

    mainLayout->addLayout(topLayout);
    mainLayout->addWidget(m_table);
    mainLayout->addLayout(bottomLayout);
}

void InventoryWidget::loadData() {
    m_table->setRowCount(0);
    QSqlQuery query("SELECT id, barcode, name, cost_price, sell_price, stock_qty FROM products ORDER BY name ASC");

    int row = 0;
    while (query.next()) {
        m_table->insertRow(row);

        auto createItem = [](QString text) {
            QTableWidgetItem *item = new QTableWidgetItem(text);
            item->setTextAlignment(Qt::AlignCenter);
            return item;
        };

        int id = query.value(0).toInt();
        QString barcode = query.value(1).toString();
        QString name = query.value(2).toString();
        double cost = query.value(3).toDouble();
        double price = query.value(4).toDouble();
        int stock = query.value(5).toInt();

        m_table->setItem(row, 0, createItem(QString::number(id)));
        m_table->setItem(row, 1, createItem(barcode));
        m_table->setItem(row, 2, createItem(name));
        m_table->setItem(row, 3, createItem(QString::number(cost)));
        m_table->setItem(row, 4, createItem(QString::number(price)));

        QTableWidgetItem *stockItem = new QTableWidgetItem(QString::number(stock));
        stockItem->setTextAlignment(Qt::AlignCenter);

        if (stock < 5) {
            stockItem->setBackground(QColor("#ffe6e6"));
            stockItem->setForeground(QColor("#cc0000"));
            stockItem->setText(QString::number(stock) + " (Low!)");
        }
        m_table->setItem(row, 5, stockItem);
        row++;
    }

    if (!m_searchInput->text().isEmpty()) {
        onSearchChanged(m_searchInput->text());
    }
}

void InventoryWidget::onSearchChanged(const QString &text) {
    QString searchStr = text.trimmed();
    for(int i = 0; i < m_table->rowCount(); ++i) {
        bool match = false;
        QTableWidgetItem *itemBarcode = m_table->item(i, 1);
        QTableWidgetItem *itemName = m_table->item(i, 2);

        if (itemBarcode && itemName) {
            if (itemName->text().contains(searchStr, Qt::CaseInsensitive) ||
                itemBarcode->text().contains(searchStr, Qt::CaseInsensitive)) {
                match = true;
            }
        }
        m_table->setRowHidden(i, !match);
    }
}

void InventoryWidget::onAddClicked() {
    AddProductDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted) {
        loadData();
    }
}

void InventoryWidget::onEditClicked() {
    int currentRow = m_table->currentRow();
    if (currentRow < 0) {
        QMessageBox msgBox(this);
        msgBox.setWindowTitle(" ");
        msgBox.setTextFormat(Qt::RichText);
        msgBox.setText("<h3 style='color: #f39c12; margin:0;'>No Selection</h3><p>Please select a product row to edit.</p>");
        msgBox.setStandardButtons(QMessageBox::Ok);
        msgBox.setStyleSheet("QMessageBox { background-color: white; } QPushButton { padding: 6px 15px; }");
        msgBox.exec();
        return;
    }

    int id = m_table->item(currentRow, 0)->text().toInt();
    QString barcode = m_table->item(currentRow, 1)->text();
    QString name = m_table->item(currentRow, 2)->text();
    double cost = m_table->item(currentRow, 3)->text().toDouble();
    double price = m_table->item(currentRow, 4)->text().toDouble();
    QString stockText = m_table->item(currentRow, 5)->text();
    int stock = stockText.split(" ").first().toInt();

    AddProductDialog dialog(this);
    dialog.loadData(id, name, barcode, cost, price, stock);

    if (dialog.exec() == QDialog::Accepted) {
        loadData();
    }
}

void InventoryWidget::onDeleteClicked() {
    int currentRow = m_table->currentRow();
    if (currentRow < 0) {
        QMessageBox msgBox(this);
        msgBox.setWindowTitle(" ");
        msgBox.setTextFormat(Qt::RichText);
        msgBox.setText("<h3 style='color: #f39c12; margin:0;'>No Selection</h3><p>Please select a product row to delete.</p>");
        msgBox.setStandardButtons(QMessageBox::Ok);
        msgBox.setStyleSheet("QMessageBox { background-color: white; } QPushButton { padding: 6px 15px; }");
        msgBox.exec();
        return;
    }

    QString productName = m_table->item(currentRow, 2)->text();
    int id = m_table->item(currentRow, 0)->text().toInt();

    QMessageBox msgBox(this);
    msgBox.setWindowTitle(" ");
    msgBox.setTextFormat(Qt::RichText);
    QString msg = QString("<h3 style='color: #d9534f; margin:0;'>Delete Product?</h3><p>Delete <b>%1</b>? Cannot be undone.</p>").arg(productName);
    msgBox.setText(msg);
    msgBox.setIcon(QMessageBox::Question);
    msgBox.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
    msgBox.setDefaultButton(QMessageBox::No);

    msgBox.setStyleSheet(
        "QMessageBox { background-color: white; }"
        "QPushButton { padding: 6px 20px; font-weight: bold; border-radius: 4px; }"
        "QPushButton[text='&Yes'] { background-color: #d9534f; color: white; border: none; }"
        "QPushButton[text='&Yes']:hover { background-color: #c9302c; }"
        "QPushButton[text='&No'] { background-color: #ecf0f1; color: #333; border: 1px solid #ccc; }"
    );

    if (msgBox.exec() == QMessageBox::Yes) {
        QSqlQuery query;
        query.prepare("DELETE FROM products WHERE id = :id");
        query.bindValue(":id", id);

        if (query.exec()) {
            loadData();
        } else {
             QMessageBox::critical(this, "Error", "Failed to delete product.");
        }
    }
}

void InventoryWidget::applyStyles() {
    this->setStyleSheet(
        "InventoryWidget { background-color: #f4f6f9; }"
        "QLabel#pageTitle { font-size: 26px; font-weight: bold; color: #2c3e50; }"
        "QLineEdit { padding: 10px; border: 1px solid #dcdcdc; border-radius: 6px; background-color: white; color: black; font-size: 14px; }"
        "QLineEdit:focus { border: 2px solid #3498db; }"
        "QPushButton { padding: 10px 20px; background-color: #3498db; color: white; border-radius: 6px; font-weight: bold; border: none; font-size: 14px; }"
        "QPushButton:hover { background-color: #2980b9; }"
        "QPushButton#btnDelete { background-color: #e74c3c; }"
        "QPushButton#btnDelete:hover { background-color: #c0392b; }"
        "QTableWidget { background-color: white; gridline-color: #eeeeee; color: #2c3e50; font-size: 15px; border: 1px solid #dcdcdc; border-radius: 4px; }"
        "QTableWidget::item { padding: 5px; }"
        "QHeaderView::section { background-color: #ecf0f1; color: #2c3e50; padding: 5px; border: none; font-weight: bold; font-size: 14px; border-bottom: 2px solid #bdc3c7; }"
    );
}