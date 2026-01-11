#include "LoginDialog.h"
#include "../../db/DatabaseManager.h"
#include <QVBoxLayout>
#include <QMessageBox>
#include <QSqlQuery>
#include <QCryptographicHash>

LoginDialog::LoginDialog(QWidget *parent) : QDialog(parent) {
    this->setWindowTitle("Login - DukanPro");
    this->setFixedSize(400, 350);
    setupUI();
    applyStyles();
}

void LoginDialog::setupUI() {
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setSpacing(20);
    layout->setContentsMargins(40, 40, 40, 40);

    QLabel *title = new QLabel("DukanPro Login", this);
    title->setAlignment(Qt::AlignCenter);
    title->setObjectName("title");

    m_userInputs = new QLineEdit(this);
    m_userInputs->setPlaceholderText("Username");

    m_passInputs = new QLineEdit(this);
    m_passInputs->setPlaceholderText("Password");
    m_passInputs->setEchoMode(QLineEdit::Password);

    m_loginBtn = new QPushButton("Login", this);
    m_loginBtn->setCursor(Qt::PointingHandCursor);
    connect(m_loginBtn, &QPushButton::clicked, this, &LoginDialog::onLoginClicked);

    layout->addWidget(title);
    layout->addWidget(m_userInputs);
    layout->addWidget(m_passInputs);
    layout->addWidget(m_loginBtn);
    layout->addStretch();
}

void LoginDialog::onLoginClicked() {
    QString user = m_userInputs->text().trimmed();
    QString pass = m_passInputs->text().trimmed();

    if (user.isEmpty() || pass.isEmpty()) {
        QMessageBox::warning(this, "Login Failed", "Please enter username and password.");
        return;
    }

    // Hash the entered password
    QString hashedPass = QString(QCryptographicHash::hash(pass.toUtf8(), QCryptographicHash::Sha256).toHex());

    QSqlQuery query;
    query.prepare("SELECT username FROM users WHERE username = :u AND password = :p");
    query.bindValue(":u", user);
    query.bindValue(":p", hashedPass);

    if (query.exec() && query.next()) {
        m_loggedInUser = query.value(0).toString(); // Save the username
        accept(); // Close dialog and return Accepted
    } else {
        QMessageBox::critical(this, "Login Failed", "Invalid Username or Password.\n(Default: admin / 12345)");
    }
}

// THIS IMPLEMENTS THE MISSING FUNCTION
QString LoginDialog::getUsername() const {
    return m_loggedInUser;
}

void LoginDialog::applyStyles() {
    this->setStyleSheet(
        "QDialog { background-color: #2c3e50; }"
        "QLabel#title { font-size: 28px; font-weight: bold; color: white; margin-bottom: 20px; }"
        "QLineEdit { padding: 12px; font-size: 16px; border: 2px solid #34495e; border-radius: 6px; color: #2c3e50; background-color: #ecf0f1; }"
        "QLineEdit:focus { border: 2px solid #3498db; }"
        "QPushButton { background-color: #27ae60; color: white; font-size: 18px; font-weight: bold; padding: 12px; border-radius: 6px; border: none; }"
        "QPushButton:hover { background-color: #2ecc71; }"
    );
}