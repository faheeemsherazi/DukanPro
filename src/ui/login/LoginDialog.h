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
    QString getUsername() const;

private slots:
    void onLoginClicked();

private:
    // UI Elements (These were missing, causing your errors)
    QLineEdit *m_usernameInput;
    QLineEdit *m_passwordInput;
    QPushButton *m_btnLogin;
    QPushButton *m_btnCancel;

    // Internal Data
    QString m_loggedInUser;

    void setupUI();
    void applyStyles();
};

#endif // LOGINDIALOG_H