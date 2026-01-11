#include "LoginDialog.h"
#include "../../db/DatabaseManager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QSqlQuery>
#include <QCryptographicHash>
#include <QGraphicsDropShadowEffect>
#include <QInputDialog> // NEW

LoginDialog::LoginDialog(QWidget *parent) : QDialog(parent) {
    setWindowFlags(Qt::FramelessWindowHint | Qt::Dialog);
    setAttribute(Qt::WA_TranslucentBackground);
    setupUI();
    applyStyles();
}

QString LoginDialog::getUsername() const { return m_usernameInput->text(); }

void LoginDialog::setupUI() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    // Main Container
    QWidget *container = new QWidget(this);
    container->setObjectName("container");
    container->setFixedSize(380, 500);

    QVBoxLayout *layout = new QVBoxLayout(container);
    layout->setSpacing(20);
    layout->setContentsMargins(40, 40, 40, 40);

    // Title
    QLabel *title = new QLabel("Welcome Back", container);
    title->setObjectName("title");
    title->setAlignment(Qt::AlignCenter);

    QLabel *subtitle = new QLabel("Please login to continue", container);
    subtitle->setStyleSheet("color: #7f8c8d; font-size: 14px; margin-bottom: 20px;");
    subtitle->setAlignment(Qt::AlignCenter);

    // Inputs
    m_usernameInput = new QLineEdit(container);
    m_usernameInput->setPlaceholderText("Username");

    m_passwordInput = new QLineEdit(container);
    m_passwordInput->setPlaceholderText("Password");
    m_passwordInput->setEchoMode(QLineEdit::Password);

    // Buttons
    m_btnLogin = new QPushButton("Login", container);
    m_btnLogin->setCursor(Qt::PointingHandCursor);
    connect(m_btnLogin, &QPushButton::clicked, this, &LoginDialog::onLoginClicked);

    m_btnCancel = new QPushButton("Exit", container);
    m_btnCancel->setObjectName("btnCancel");
    m_btnCancel->setCursor(Qt::PointingHandCursor);
    connect(m_btnCancel, &QPushButton::clicked, this, &QDialog::reject);

    // Forgot Password Link
    QPushButton *btnForgot = new QPushButton("Forgot Password?", container);
    btnForgot->setStyleSheet("color: #7f8c8d; border: none; font-size: 12px; text-decoration: underline; background: transparent;");
    btnForgot->setCursor(Qt::PointingHandCursor);

    connect(btnForgot, &QPushButton::clicked, [=]() {
        bool ok;
        QString pin = QInputDialog::getText(this, "Reset Password",
                                          "Enter Master Recovery PIN (Default: 9999):",
                                          QLineEdit::Password, "", &ok);
        if (ok && !pin.isEmpty()) {
            if (pin == "9999") { // HARDCODED MASTER PIN
                QSqlQuery q;
                // Reset to '12345' (Hash: 599447...)
                QString defaultHash = "5994471abb01112afcc18159f6cc74b4f511b99806da59b3caf5a9c173cacfc5";
                q.exec("UPDATE users SET password = '" + defaultHash + "' WHERE username = 'admin'");
                QMessageBox::information(this, "Reset Success", "Password has been reset to: 12345");
            } else {
                QMessageBox::warning(this, "Error", "Incorrect Master PIN.");
            }
        }
    });

    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addWidget(m_usernameInput);
    layout->addWidget(m_passwordInput);
    layout->addWidget(m_btnLogin);
    layout->addWidget(m_btnCancel);
    layout->addWidget(btnForgot);
    layout->addStretch();

    mainLayout->addWidget(container);
}

void LoginDialog::onLoginClicked() {
    QString username = m_usernameInput->text();
    QString password = m_passwordInput->text();

    QByteArray hashedPassword = QCryptographicHash::hash(password.toUtf8(), QCryptographicHash::Sha256).toHex();

    QSqlQuery query;
    query.prepare("SELECT role FROM users WHERE username = :u AND password = :p");
    query.bindValue(":u", username);
    query.bindValue(":p", QString(hashedPassword));

    if (query.exec() && query.next()) {
        m_loggedInUser = username;
        accept();
    } else {
        QMessageBox::warning(this, "Login Failed", "Invalid username or password.");
    }
}

void LoginDialog::applyStyles() {
    this->setStyleSheet(
        "QDialog { background-color: transparent; }"
        "QWidget#container { background-color: white; border-radius: 12px; border: 2px solid #bdc3c7; }"
        "QLabel#title { font-size: 26px; font-weight: bold; color: #2c3e50; }"
        "QLineEdit { padding: 12px; border: 2px solid #ecf0f1; border-radius: 6px; font-size: 14px; background: white; color: black; }"
        "QLineEdit:focus { border: 2px solid #3498db; }"
        "QPushButton { padding: 12px; border-radius: 6px; font-weight: bold; font-size: 14px; }"
        "QPushButton:hover { background-color: #2980b9; }"
        "QPushButton#btnCancel { background-color: #e74c3c; color: white; border: none; }"
        "QPushButton#btnCancel:hover { background-color: #c0392b; }"
    );

    m_btnLogin->setStyleSheet("background-color: #27ae60; color: white; border: none;");
}