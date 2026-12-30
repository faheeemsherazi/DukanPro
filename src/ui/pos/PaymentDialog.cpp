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
    container->setMinimumWidth(380);

    QVBoxLayout *layout = new QVBoxLayout(container);
    layout->setSpacing(8);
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
    QLabel *lblCash = new QLabel("Amount received (Rs.)", container);
    m_inputCash = new QLineEdit(container);
    m_inputCash->setPlaceholderText("Enter Amount...");
    auto validator = new QDoubleValidator(0, 1000000, 2, this);
    auto locale = QLocale::c();
    locale.setNumberOptions(QLocale::RejectGroupSeparator);
    validator->setLocale(locale);
    validator->setNotation(QDoubleValidator::StandardNotation);
    m_inputCash->setValidator(validator);
    connect(m_inputCash, &QLineEdit::textChanged, this, &PaymentDialog::calculateTotals);

    QLabel *lblMode = new QLabel("Payment Mode:", container);
    m_comboMode = new QComboBox(container);
    m_comboMode->addItems({"Cash", "Card", "EasyPaisa", "JazzCash", "Bank Transfer"});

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

    layout->addWidget(lblMode);
    layout->addWidget(m_comboMode);
    layout->addWidget(lblCash);
    auto amounts = new QHBoxLayout;
    auto exact = new QPushButton("Exact", container);
    exact->setStyleSheet("background: #2463aa;");
    exact->setAutoDefault(false);
    amounts->addWidget(m_inputCash);
    amounts->addWidget(exact);
    layout->addLayout(amounts);
    connect(exact, &QPushButton::clicked, this, [this, totalPayable] {
        m_inputCash->setText(QString::number(totalPayable, 'f', 2));
    });
    connect(m_comboMode, &QComboBox::currentTextChanged, this, [this](const QString &mode) {
        m_btnConfirm->setText(mode == "Card" ? "Record terminal payment" : "Confirm payment");
        calculateTotals(m_inputCash->text());
    });
    layout->addWidget(m_lblChangeOrDebt);
    layout->addStretch();
    layout->addLayout(btnLayout);

    mainLayout->addWidget(container);
}

void PaymentDialog::calculateTotals(const QString &text) {
    const auto paid = qRound64(text.toDouble() * 100);
    const auto due = qRound64((m_billAmount + m_oldDebt) * 100);
    const bool cash = getPaymentMode() == "Cash";
    QString error;
    if (!m_inputCash->hasAcceptableInput()) error = "Enter a valid amount";
    else if (!cash && (paid <= 0 || paid > due)) error = "Check payment amount";
    else if (!m_customerId && paid < due) error = "Walk-ins must pay in full";
    m_btnConfirm->setEnabled(error.isEmpty());
    m_lblChangeOrDebt->setStyleSheet(!error.isEmpty() || paid < due ?
        "color:#b43830; font-weight:bold;" : "color:#08775b; font-weight:bold;");
    m_lblChangeOrDebt->setText(!error.isEmpty() ? error :
        QString(paid < due ? "Balance due: Rs. %1" : "Change: Rs. %1")
            .arg(qAbs(paid - due) / 100.0, 0, 'f', 2));
}

void PaymentDialog::onConfirmClicked() {
    if (getPaymentMode() == "Card" &&
        QMessageBox::question(this, "External card terminal",
            QString("Has the terminal approved Rs. %1? DukanPro only records the payment.")
                .arg(getCashPaid(), 0, 'f', 2),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
        return;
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