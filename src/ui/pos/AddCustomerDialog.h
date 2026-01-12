#ifndef ADDCUSTOMERDIALOG_H
#define ADDCUSTOMERDIALOG_H

#include <QDialog>
#include <QLineEdit>

class AddCustomerDialog : public QDialog {
    Q_OBJECT

public:
    explicit AddCustomerDialog(QWidget *parent = nullptr);

private slots:
    void onSave(); // <--- The function that saves to DB

private:
    QLineEdit *m_nameEdit;
    QLineEdit *m_phoneEdit;
    QLineEdit *m_emailEdit;

    void setupUI();
};

#endif // ADDCUSTOMERDIALOG_H