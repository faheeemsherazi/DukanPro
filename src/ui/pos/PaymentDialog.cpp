#include "PaymentDialog.h"
#include <QMessageBox>
#include <QDoubleValidator>

PaymentDialog::PaymentDialog(double bill, int customer, const QString &name, double debt, QWidget *parent)
    : QDialog(parent), due(qRound64((bill+debt)*100)), walkIn(customer==0) {
    setWindowTitle("Checkout");
    setMinimumWidth(420);
    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins(24,24,24,24);
    layout->setSpacing(14);
    auto heading = new QLabel(name);
    heading->setTextFormat(Qt::PlainText);
    heading->setWordWrap(true);
    heading->setObjectName("heading");
    layout->addWidget(heading);
    layout->addWidget(new QLabel(QString("Sale  Rs. %1      Previous balance  Rs. %2")
        .arg(bill,0,'f',2).arg(debt,0,'f',2)));
    auto total = new QLabel(QString("Due   Rs. %1").arg(due/100.0,0,'f',2));
    total->setObjectName("title");
    layout->addWidget(total);
    mode = new QComboBox;
    mode->addItems({"Cash","Card","Cash + Card","EasyPaisa","JazzCash","Bank Transfer"});
    layout->addWidget(mode);
    auto prompt = new QLabel("Amount received (Rs.)");
    layout->addWidget(prompt);
    auto amounts = new QHBoxLayout;
    input = new QLineEdit;
    auto validator = new QDoubleValidator(0,100000000,2,this);
    auto locale = QLocale::c();
    locale.setNumberOptions(QLocale::RejectGroupSeparator);
    validator->setLocale(locale);
    validator->setNotation(QDoubleValidator::StandardNotation);
    input->setValidator(validator);
    amounts->addWidget(input);
    auto exact = new QPushButton("Exact");
    exact->setAutoDefault(false);
    amounts->addWidget(exact);
    layout->addLayout(amounts);
    balance = new QLabel;
    layout->addWidget(balance);
    auto buttons = new QHBoxLayout;
    auto cancel = new QPushButton("Cancel");
    cancel->setAutoDefault(false);
    confirm = new QPushButton("Confirm Payment");
    confirm->setObjectName("btnConfirm");
    confirm->setDefault(true);
    buttons->addWidget(cancel);
    buttons->addWidget(confirm);
    layout->addLayout(buttons);
    connect(cancel,&QPushButton::clicked,this,&QDialog::reject);
    connect(input,&QLineEdit::textChanged,this,&PaymentDialog::calculateTotals);
    connect(exact,&QPushButton::clicked,this,[this]{input->setText(QString::number(due/100.0,'f',2));});
    connect(mode,&QComboBox::currentTextChanged,this,[this,prompt,exact]{
        prompt->setText(split()?"Cash portion (Rs.)   /   Remainder on card":"Amount received (Rs.)");
        exact->setVisible(!split());
        confirm->setText(split() || getPaymentMode()=="Card" ? "Record terminal payment":"Confirm Payment");
        calculateTotals();
    });
    connect(confirm,&QPushButton::clicked,this,[this]{
        if(cardAmount()>0 && QMessageBox::question(this,"External card terminal",
            QString("Has the terminal approved Rs. %1? DukanPro only records the payment.")
            .arg(cardAmount(),0,'f',2),QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)
            return;
        accept();
    });
    calculateTotals();
    input->setFocus();
}

void PaymentDialog::calculateTotals() {
    const auto paid = qRound64(input->text().toDouble()*100);
    QString error;
    if (!input->hasAcceptableInput()) error="Enter a valid amount";
    else if (split() && (paid<=0 || paid>=due)) error="Enter less than the total for cash";
    else if (getPaymentMode()!="Cash" && (paid<=0 || paid>due)) error="Check payment amount";
    else if (!split() && walkIn && paid<due) error="Walk-ins must pay in full";
    confirm->setEnabled(error.isEmpty());
    auto message=split()?"Charge on terminal":paid<due?"Balance due":"Change";
    balance->setText(error.isEmpty()?QString("%1   Rs. %2").arg(message).arg(qAbs(due-paid)/100.0,0,'f',2):error);
}

QString PaymentDialog::getPaymentMode() const { return mode->currentText(); }
bool PaymentDialog::split() const { return getPaymentMode()=="Cash + Card"; }
double PaymentDialog::getCashPaid() const { return split()?due/100.0:input->text().toDouble(); }
double PaymentDialog::cardAmount() const {
    if(split()) return (due-qRound64(input->text().toDouble()*100))/100.0;
    return getPaymentMode()=="Card"?getCashPaid():0;
}
