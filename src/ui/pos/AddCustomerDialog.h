#ifndef ADDCUSTOMERDIALOG_H
#define ADDCUSTOMERDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QGraphicsDropShadowEffect>

class AddCustomerDialog : public QDialog {
    Q_OBJECT

public:
    explicit AddCustomerDialog(QWidget *parent = nullptr);

    // Getters to retrieve data after saving
    QString getName() const;
    QString getPhone() const;
    QString getEmail() const;

private:
    QLineEdit *m_nameInput;
    QLineEdit *m_phoneInput;
    QLineEdit *m_emailInput;

    QPushButton *m_btnSave;
    QPushButton *m_btnCancel;

    void setupUI();
    void applyStyles();
};

#endif // ADDCUSTOMERDIALOG_H