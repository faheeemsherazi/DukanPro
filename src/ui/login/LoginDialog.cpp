#include "db/Passwords.h"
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
    setWindowTitle("DukanPro   /   Store access");
    setupUI();
}

QString LoginDialog::getUsername() const { return m_usernameInput->text(); }

void LoginDialog::setupUI() {
    QSqlQuery users("SELECT count(*) FROM users");
    bool first = users.next() && users.value(0).toInt() == 0;
    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins(38,38,38,38);
    layout->setSpacing(16);
    setMinimumWidth(410);
    auto brand = new QLabel("D U K A N   /   P R O");
    brand->setStyleSheet("color:#087b65;font-weight:bold");
    layout->addWidget(brand);
    auto title = new QLabel(first ? "Create your store" : "Welcome Back");
    title->setObjectName("title");
    layout->addWidget(title);
    layout->addWidget(new QLabel(first ? "Set an admin password of at least 10 characters." : "Sign in to open the register."));
    m_usernameInput = new QLineEdit;
    m_usernameInput->setPlaceholderText("Username");
    if (first) { m_usernameInput->setText("admin"); m_usernameInput->setReadOnly(true); }
    layout->addWidget(m_usernameInput);
    m_passwordInput = new QLineEdit;
    m_passwordInput->setPlaceholderText("Password");
    m_passwordInput->setEchoMode(QLineEdit::Password);
    layout->addWidget(m_passwordInput);
    auto repeat = new QLineEdit;
    repeat->setEchoMode(QLineEdit::Password);
    repeat->setPlaceholderText("Confirm password");
    repeat->setVisible(first);
    layout->addWidget(repeat);
    m_btnLogin = new QPushButton(first ? "Create administrator" : "Sign in");
    m_btnLogin->setObjectName("primary");
    m_btnLogin->setDefault(true);
    layout->addWidget(m_btnLogin);
    connect(m_btnLogin,&QPushButton::clicked,this,[this,first,repeat] {
        if (first) {
            auto password = m_passwordInput->text();
            if (password.size()<10 || password!=repeat->text()) {
                QMessageBox::warning(this,"Check password","Enter matching passwords of 10 or more characters.");
                return;
            }
            QSqlQuery q;
            q.prepare("INSERT INTO users(username,password,role) SELECT 'admin',?, 'admin' WHERE NOT EXISTS(SELECT 1 FROM users)");
            q.addBindValue(Passwords::encode(password));
            if (!q.exec() || q.numRowsAffected()!=1) {
                QMessageBox::warning(this,"Setup failed","Could not create admin. Restart and check database permissions.");
                return;
            }
        }
        onLoginClicked();
    });
}

void LoginDialog::onLoginClicked() {
    QString username = m_usernameInput->text();
    QString password = m_passwordInput->text();

    QSqlQuery query;
    query.prepare("SELECT password FROM users WHERE username = ?");
    query.addBindValue(username);
    if (query.exec() && query.next() && Passwords::matches(password,query.value(0).toString())) {
        m_loggedInUser = username;
        accept();
    } else {
        QMessageBox::warning(this, "Login Failed", "Invalid username or password.");
    }
}
