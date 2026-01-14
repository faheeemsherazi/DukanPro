#ifndef ADDPRODUCTDIALOG_H
#define ADDPRODUCTDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QSpinBox>
#include <QDoubleSpinBox>

class AddProductDialog : public QDialog {
    Q_OBJECT

public:
    // Constructor now accepts an optional ID. Default is -1 (Add Mode).
    explicit AddProductDialog(QWidget *parent = nullptr, int productId = -1);

private slots:
    void onSave();

private:
    int m_productId;      // Stores the ID of the product being edited
    bool m_editMode;      // True if editing, False if adding new

    QLineEdit *m_nameEdit;
    QLineEdit *m_barcodeEdit;
    QDoubleSpinBox *m_buyPriceEdit; // Cost
    QDoubleSpinBox *m_sellPriceEdit; // Price
    QSpinBox *m_stockEdit;

    void setupUI();
    void loadProductData(); // Fetches data from DB for editing
};

#endif // ADDPRODUCTDIALOG_H