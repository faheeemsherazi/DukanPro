#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>

class LoginDialog : public QDialog {
    Q_OBJECT

public:
    explicit LoginDialog(QWidget *parent = nullptr);

    // THIS IS THE MISSING FUNCTION CAUSING THE ERROR
    QString getUsername() const;

private slots:
    void onLoginClicked();

private:
    QLineEdit *m_userInputs;
    QLineEdit *m_passInputs;
    QPushButton *m_loginBtn;
    QLabel *m_statusLabel;
    QString m_loggedInUser; // Variable to store the name

    void setupUI();
    void applyStyles();
};

#endif // LOGINDIALOG_H