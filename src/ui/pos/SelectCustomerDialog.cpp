#include "SelectCustomerDialog.h"
#include "../../db/DatabaseManager.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>

SelectCustomerDialog::SelectCustomerDialog(QWidget *parent) : QDialog(parent) {
    // 1. Setup Window (Frameless)
    setWindowFlags(Qt::FramelessWindowHint | Qt::Dialog);
    setAttribute(Qt::WA_TranslucentBackground);

    setupUI();
    applyStyles();
    loadCustomers();
}

void SelectCustomerDialog::setupUI() {
    // Parent = this (Memory Safe)
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    // Main White Card
    QWidget *container = new QWidget(this);
    container->setObjectName("container");
    container->setFixedSize(400, 500);

    QVBoxLayout *layout = new QVBoxLayout(container);
    layout->setSpacing(15);
    layout->setContentsMargins(25, 25, 25, 25);

    // Title
    QLabel *title = new QLabel("<h3 style='color:#2c3e50; margin:0;'>Select Customer</h3>", container);
    title->setTextFormat(Qt::RichText);
    title->setAlignment(Qt::AlignCenter);

    // Search Bar
    m_searchInput = new QLineEdit(container);
    m_searchInput->setPlaceholderText("🔍 Search by Name or Phone...");
    connect(m_searchInput, &QLineEdit::textChanged, this, &SelectCustomerDialog::onSearchChanged);

    // List Widget
    m_listWidget = new QListWidget(container);
    m_listWidget->setFocusPolicy(Qt::NoFocus);
    connect(m_listWidget, &QListWidget::itemDoubleClicked, this, &SelectCustomerDialog::onConfirm);

    // Buttons
    QHBoxLayout *btnLayout = new QHBoxLayout();
    m_btnCancel = new QPushButton("Cancel", container);
    m_btnCancel->setObjectName("btnCancel");
    m_btnCancel->setCursor(Qt::PointingHandCursor);

    m_btnSelect = new QPushButton("Select", container);
    m_btnSelect->setObjectName("btnSelect");
    m_btnSelect->setCursor(Qt::PointingHandCursor);

    btnLayout->addWidget(m_btnCancel);
    btnLayout->addWidget(m_btnSelect);

    connect(m_btnCancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_btnSelect, &QPushButton::clicked, this, &SelectCustomerDialog::onConfirm);

    layout->addWidget(title);
    layout->addWidget(m_searchInput);
    layout->addWidget(m_listWidget);
    layout->addLayout(btnLayout);

    mainLayout->addWidget(container);
}

void SelectCustomerDialog::loadCustomers() {
    m_listWidget->clear();
    QSqlQuery query("SELECT id, name, phone FROM customers ORDER BY name ASC");

    while(query.next()) {
        int id = query.value(0).toInt();
        QString name = query.value(1).toString();
        QString phone = query.value(2).toString();

        QString displayText = name;
        if (!phone.isEmpty()) {
            displayText += " (" + phone + ")";
        }

        QListWidgetItem *item = new QListWidgetItem(displayText);
        item->setData(Qt::UserRole, id);
        item->setData(Qt::UserRole + 1, name);
        item->setData(Qt::UserRole + 2, phone);

        m_listWidget->addItem(item);
    }
}

void SelectCustomerDialog::onSearchChanged(const QString &text) {
    for(int i = 0; i < m_listWidget->count(); ++i) {
        QListWidgetItem *item = m_listWidget->item(i);
        QString name = item->data(Qt::UserRole + 1).toString();
        QString phone = item->data(Qt::UserRole + 2).toString();

        bool match = name.contains(text, Qt::CaseInsensitive) ||
                     phone.contains(text, Qt::CaseInsensitive);

        m_listWidget->setRowHidden(i, !match);
    }
}

void SelectCustomerDialog::onConfirm() {
    if (m_listWidget->currentItem()) {
        m_selectedId = m_listWidget->currentItem()->data(Qt::UserRole).toInt();
        m_selectedName = m_listWidget->currentItem()->data(Qt::UserRole + 1).toString();
        accept();
    } else {
        QMessageBox::warning(this, "Select", "Please select a customer from the list.");
    }
}

int SelectCustomerDialog::getSelectedId() const { return m_selectedId; }
QString SelectCustomerDialog::getSelectedName() const { return m_selectedName; }

void SelectCustomerDialog::applyStyles() {
    this->setStyleSheet(
        // Force WHITE background on everything to fix Dark Mode issues
        "QWidget#container { background-color: white; border-radius: 12px; border: 2px solid #bdc3c7; }"

        "QLineEdit { padding: 12px; border: 1px solid #ccc; border-radius: 6px; font-size: 14px; background: #fafafa; color: black; }"
        "QLineEdit:focus { border: 2px solid #3498db; background: white; }"

        // FIXED: Added 'background-color: white' here
        "QListWidget { background-color: white; border: 1px solid #eee; border-radius: 6px; font-size: 14px; color: #333; outline: none; }"

        "QListWidget::item { padding: 10px; border-bottom: 1px solid #f9f9f9; }"
        "QListWidget::item:selected { background-color: #e3f2fd; color: #2c3e50; border-radius: 4px; }"

        "QPushButton { padding: 10px; border-radius: 6px; font-weight: bold; font-size: 13px; border: none; }"
        "QPushButton#btnSelect { background-color: #27ae60; color: white; }"
        "QPushButton#btnSelect:hover { background-color: #219150; }"
        "QPushButton#btnCancel { background-color: #e74c3c; color: white; }"
        "QPushButton#btnCancel:hover { background-color: #c0392b; }"
    );
}