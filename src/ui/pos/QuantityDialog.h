#ifndef QUANTITYDIALOG_H
#define QUANTITYDIALOG_H

#include <QDialog>
#include <QSpinBox>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QGraphicsDropShadowEffect>

class QuantityDialog : public QDialog {
    Q_OBJECT

public:
    explicit QuantityDialog(const QString &productName, double price, int maxStock, QWidget *parent = nullptr);
    int getQuantity() const;

private:
    QSpinBox *m_qtyInput;
    QPushButton *m_btnConfirm;
    QPushButton *m_btnCancel;

    void setupUI(const QString &productName, double price);
    void applyStyles();
};

#endif // QUANTITYDIALOG_H