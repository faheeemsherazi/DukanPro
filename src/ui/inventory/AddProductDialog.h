#ifndef ADDPRODUCTDIALOG_H
#define ADDPRODUCTDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QLabel>

class AddProductDialog : public QDialog {
    Q_OBJECT

public:
    explicit AddProductDialog(QWidget *parent = nullptr);
    void loadData(int id, const QString &name, const QString &barcode, double cost, double price, int stock);

private slots:
    void onSaveClicked();

private:
    QLineEdit *m_nameInput;
    QLineEdit *m_barcodeInput;
    QDoubleSpinBox *m_costInput;
    QDoubleSpinBox *m_priceInput;
    QSpinBox *m_stockInput;
    QPushButton *m_btnSave;
    QPushButton *m_btnCancel;
    QLabel *m_titleLabel;
    int m_editProductId = -1;

    void setupUI();
    void applyStyles();
};

#endif // ADDPRODUCTDIALOG_H