#include "PaymentDialog.h"
#include <QMessageBox>
#include <QDoubleValidator>
#include <QDateTime>
#include <QSqlQuery> // Need this to fetch Shop Name

PaymentDialog::PaymentDialog(double billAmount, int customerId, const QString &customerName, double oldDebt, QWidget *parent)
    : QDialog(parent), m_billAmount(billAmount), m_customerId(customerId), m_oldDebt(oldDebt) {

    setWindowFlags(Qt::FramelessWindowHint | Qt::Dialog);
    setAttribute(Qt::WA_TranslucentBackground);

    setupUI(customerName);
    applyStyles();
}

void PaymentDialog::setupUI(const QString &customerName) {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0,0,0,0);

    QWidget *container = new QWidget(this);
    container->setObjectName("container");
    container->setFixedSize(450, 700);

    QVBoxLayout *layout = new QVBoxLayout(container);
    layout->setSpacing(15);
    layout->setContentsMargins(30, 30, 30, 30);

    // --- 1. SHOP NAME HEADER (Receipt Style) ---
    // Fetch Shop Name from DB
    QString shopName = "DukanPro Store"; // Default
    QSqlQuery q("SELECT shop_name FROM settings WHERE id = 1");
    if(q.next()) shopName = q.value(0).toString();

    QLabel *lblShopName = new QLabel(shopName, container);
    lblShopName->setAlignment(Qt::AlignCenter);
    lblShopName->setStyleSheet("font-size: 24px; font-weight: bold; color: #2c3e50; text-transform: uppercase; letter-spacing: 1px;");

    QLabel *lblTitle = new QLabel("Checkout & Receipt", container);
    lblTitle->setAlignment(Qt::AlignCenter);
    lblTitle->setStyleSheet("font-size: 14px; color: #7f8c8d; margin-bottom: 5px;");

    QString dateTimeStr = QDateTime::currentDateTime().toString("dd MMM yyyy  |  hh:mm AP");
    QLabel *lblDate = new QLabel(dateTimeStr, container);
    lblDate->setAlignment(Qt::AlignCenter);
    lblDate->setStyleSheet("color: #7f8c8d; font-size: 13px; font-weight: bold; margin-bottom: 15px;");

    // --- Customer Info ---
    QLabel *lblCustomer = new QLabel(QString("Customer: <b>%1</b>").arg(customerName), container);
    lblCustomer->setAlignment(Qt::AlignCenter);
    lblCustomer->setStyleSheet("font-size: 16px; color: #2c3e50; margin-bottom: 10px;");

    // --- Calculations ---
    QLabel *lblOldDebt = new QLabel(QString("Previous Debt: Rs. %1").arg(m_oldDebt), container);
    lblOldDebt->setStyleSheet("color: #c0392b; font-weight: bold; font-size: 15px;");

    QLabel *lblBill = new QLabel(QString("Current Bill: Rs. %1").arg(m_billAmount), container);
    lblBill->setStyleSheet("font-size: 15px; color: #2c3e50;");

    double totalPayable = m_billAmount + m_oldDebt;
    m_lblGrandTotal = new QLabel(QString("TOTAL PAYABLE: Rs. %1").arg(totalPayable), container);
    m_lblGrandTotal->setObjectName("grandTotal");
    m_lblGrandTotal->setAlignment(Qt::AlignCenter);

    // --- Inputs ---
    QLabel *lblCash = new QLabel("Cash Received:", container);
    m_inputCash = new QLineEdit(container);
    m_inputCash->setPlaceholderText("Enter Amount...");
    m_inputCash->setValidator(new QDoubleValidator(0, 1000000, 2, this));
    connect(m_inputCash, &QLineEdit::textChanged, this, &PaymentDialog::calculateTotals);

    QLabel *lblMode = new QLabel("Payment Mode:", container);
    m_comboMode = new QComboBox(container);
    m_comboMode->addItems({"Cash", "EasyPaisa", "JazzCash", "Bank Transfer"});

    // --- Balance ---
    m_lblChangeOrDebt = new QLabel("Balance: Rs. 0", container);
    m_lblChangeOrDebt->setObjectName("balanceLabel");
    m_lblChangeOrDebt->setAlignment(Qt::AlignCenter);

    // --- Buttons ---
    QHBoxLayout *btnLayout = new QHBoxLayout;
    m_btnCancel = new QPushButton("Cancel", container);
    m_btnCancel->setObjectName("btnCancel");

    m_btnConfirm = new QPushButton("Confirm Payment", container);
    m_btnConfirm->setObjectName("btnConfirm");
    m_btnConfirm->setEnabled(false);

    connect(m_btnCancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_btnConfirm, &QPushButton::clicked, this, &PaymentDialog::onConfirmClicked);

    btnLayout->addWidget(m_btnCancel);
    btnLayout->addWidget(m_btnConfirm);

    // Add widgets
    layout->addWidget(lblShopName); // <--- Added Shop Name
    layout->addWidget(lblTitle);
    layout->addWidget(lblDate);
    layout->addWidget(lblCustomer);
    layout->addWidget(new QLabel("---------------------------------", container));
    layout->addWidget(lblOldDebt);
    layout->addWidget(lblBill);
    layout->addWidget(m_lblGrandTotal);
    layout->addSpacing(10);
    layout->addWidget(lblCash);
    layout->addWidget(m_inputCash);
    layout->addWidget(lblMode);
    layout->addWidget(m_comboMode);
    layout->addWidget(m_lblChangeOrDebt);
    layout->addStretch();
    layout->addLayout(btnLayout);

    mainLayout->addWidget(container);
}

void PaymentDialog::calculateTotals(const QString &text) {
    double cash = text.toDouble();
    double totalPayable = m_billAmount + m_oldDebt;
    double diff = cash - totalPayable;

    if (m_customerId == 0) {
        if (cash < m_billAmount) {
            m_lblChangeOrDebt->setText("Walk-in must pay full Bill!");
            m_lblChangeOrDebt->setStyleSheet("color: red; font-weight: bold; font-size: 16px;");
            m_btnConfirm->setEnabled(false);
        } else {
            m_lblChangeOrDebt->setText(QString("Change: Rs. %1").arg(cash - m_billAmount));
            m_lblChangeOrDebt->setStyleSheet("color: green; font-weight: bold; font-size: 18px;");
            m_btnConfirm->setEnabled(true);
        }
    } else {
        if (diff >= 0) {
            m_lblChangeOrDebt->setText(QString("Change: Rs. %1").arg(diff));
            m_lblChangeOrDebt->setStyleSheet("color: green; font-weight: bold; font-size: 18px;");
        } else {
            m_lblChangeOrDebt->setText(QString("New Ending Debt: Rs. %1").arg(abs(diff)));
            m_lblChangeOrDebt->setStyleSheet("color: #c0392b; font-weight: bold; font-size: 18px;");
        }
        m_btnConfirm->setEnabled(true);
    }
}

void PaymentDialog::onConfirmClicked() {
    accept();
}

double PaymentDialog::getCashPaid() const { return m_inputCash->text().toDouble(); }
QString PaymentDialog::getPaymentMode() const { return m_comboMode->currentText(); }

void PaymentDialog::applyStyles() {
    this->setStyleSheet(
        "QWidget#container { background-color: white; border-radius: 8px; border: 2px solid #ccc; }"
        "QLabel { color: #2c3e50; }"
        "QLabel#grandTotal { font-size: 20px; font-weight: bold; color: #2c3e50; background-color: #ecf0f1; padding: 10px; border-radius: 4px; }"
        "QLineEdit { padding: 10px; font-size: 16px; border: 2px solid #bdc3c7; border-radius: 4px; color: black; background-color: white; selection-background-color: #3498db; }"
        "QLineEdit:focus { border: 2px solid #3498db; }"
        "QComboBox { padding: 8px; font-size: 14px; border: 1px solid #bdc3c7; color: black; background-color: white; border-radius: 4px; }"
        "QComboBox::drop-down { border: none; }"
        "QComboBox QAbstractItemView { background-color: white; color: black; outline: none; }"
        "QPushButton { padding: 12px; font-size: 14px; font-weight: bold; border-radius: 4px; border: none; color: white; }"
        "QPushButton#btnConfirm { background-color: #27ae60; }"
        "QPushButton#btnConfirm:hover { background-color: #2ecc71; }"
        "QPushButton#btnConfirm:disabled { background-color: #95a5a6; }"
        "QPushButton#btnCancel { background-color: #e74c3c; }"
    );
}