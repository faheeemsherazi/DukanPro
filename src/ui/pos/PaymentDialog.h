#ifndef PAYMENTDIALOG_H
#define PAYMENTDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QLabel>
#include <QComboBox>
#include <QPushButton>
#include <QVBoxLayout>

class PaymentDialog : public QDialog {
    Q_OBJECT

public:
    // We pass the Bill Amount AND Old Debt to this dialog
    explicit PaymentDialog(double billAmount, int customerId, const QString &customerName, double oldDebt, QWidget *parent = nullptr);

    double getCashPaid() const;
    QString getPaymentMode() const;

    double cardAmount() const;
    bool split() const;

private:
    void calculateTotals();
    qint64 due;
    bool walkIn;
    QLineEdit *input;
    QComboBox *mode;
    QLabel *balance;
    QPushButton *confirm;
};
#endif
