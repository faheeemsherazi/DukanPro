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

private slots:
    void calculateTotals(const QString &text); // Live math calculation
    void onConfirmClicked();

private:
    double m_billAmount;
    double m_oldDebt;
    int m_customerId;

    QLabel *m_lblTotalPayable;
    QLabel *m_lblOldDebt;
    QLabel *m_lblGrandTotal; // Bill + Debt

    QLineEdit *m_inputCash;
    QComboBox *m_comboMode;
    QLabel *m_lblChangeOrDebt; // Shows Green (Change) or Red (New Debt)

    QPushButton *m_btnConfirm;
    QPushButton *m_btnCancel;

    void setupUI(const QString &customerName);
    void applyStyles();
};

#endif // PAYMENTDIALOG_H