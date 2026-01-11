#include "SettingsWidget.h"
#include "../../db/DatabaseManager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>
#include <QCryptographicHash>
#include <QFrame>

SettingsWidget::SettingsWidget(QWidget *parent) : QWidget(parent) {
    setupUI();
    loadSettings();
    applyStyles();
}

void SettingsWidget::refresh() {
    loadSettings();
}

void SettingsWidget::setupUI() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setAlignment(Qt::AlignCenter);
    mainLayout->setContentsMargins(20, 20, 20, 20);

    // Card Container (Forces White Background)
    QFrame *card = new QFrame(this);
    card->setObjectName("card");
    card->setFixedWidth(500);

    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setSpacing(20);
    layout->setContentsMargins(40, 40, 40, 40);

    // Header
    QLabel *mainTitle = new QLabel("⚙ Settings", card);
    mainTitle->setObjectName("mainTitle");
    mainTitle->setAlignment(Qt::AlignCenter);
    layout->addWidget(mainTitle);

    // Shop Details
    QLabel *lblShop = new QLabel("🏪 Shop Branding", card);
    lblShop->setObjectName("sectionHeader");

    m_shopNameInput = new QLineEdit(card);
    m_shopNameInput->setPlaceholderText("Shop Name");

    m_shopPhoneInput = new QLineEdit(card);
    m_shopPhoneInput->setPlaceholderText("Shop Contact Number");

    m_btnSaveDetails = new QPushButton("Save Details", card);
    m_btnSaveDetails->setCursor(Qt::PointingHandCursor);
    connect(m_btnSaveDetails, &QPushButton::clicked, this, &SettingsWidget::onSaveShopDetails);

    layout->addWidget(lblShop);
    layout->addWidget(m_shopNameInput);
    layout->addWidget(m_shopPhoneInput);
    layout->addWidget(m_btnSaveDetails);

    // Divider
    QFrame *line = new QFrame(card);
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    line->setStyleSheet("background-color: #ecf0f1; margin: 15px 0;");
    layout->addWidget(line);

    // Security
    QLabel *lblSec = new QLabel("🔐 Security", card);
    lblSec->setObjectName("sectionHeader");

    m_currentPassInput = new QLineEdit(card);
    m_currentPassInput->setPlaceholderText("Current Password");
    m_currentPassInput->setEchoMode(QLineEdit::Password);

    m_newPassInput = new QLineEdit(card);
    m_newPassInput->setPlaceholderText("New Password");
    m_newPassInput->setEchoMode(QLineEdit::Password);

    m_btnChangePass = new QPushButton("Update Password", card);
    m_btnChangePass->setObjectName("btnDanger");
    m_btnChangePass->setCursor(Qt::PointingHandCursor);
    connect(m_btnChangePass, &QPushButton::clicked, this, &SettingsWidget::onChangePassword);

    layout->addWidget(lblSec);
    layout->addWidget(m_currentPassInput);
    layout->addWidget(m_newPassInput);
    layout->addWidget(m_btnChangePass);
    layout->addStretch();

    mainLayout->addWidget(card);
}

void SettingsWidget::loadSettings() {
    QSqlQuery query("SELECT shop_name, shop_phone FROM settings WHERE id = 1");
    if (query.next()) {
        m_shopNameInput->setText(query.value(0).toString());
        m_shopPhoneInput->setText(query.value(1).toString());
    }
}

void SettingsWidget::onSaveShopDetails() {
    QString name = m_shopNameInput->text();
    QString phone = m_shopPhoneInput->text();

    QSqlQuery query;
    query.prepare("UPDATE settings SET shop_name = :n, shop_phone = :p WHERE id = 1");
    query.bindValue(":n", name);
    query.bindValue(":p", phone);

    if (query.exec()) {
        QMessageBox::information(this, "Success", "Shop details updated!");
        emit shopDetailsUpdated(name);
    } else {
        QMessageBox::critical(this, "Error", "Failed to save settings.");
    }
}

void SettingsWidget::onChangePassword() {
    QString currentPass = m_currentPassInput->text();
    QString newPass = m_newPassInput->text();

    if (newPass.isEmpty()) {
         QMessageBox::warning(this, "Error", "New password cannot be empty!");
         return;
    }

    QByteArray hashedCurrent = QCryptographicHash::hash(currentPass.toUtf8(), QCryptographicHash::Sha256).toHex();
    QByteArray hashedNew = QCryptographicHash::hash(newPass.toUtf8(), QCryptographicHash::Sha256).toHex();

    QSqlQuery checkQuery;
    checkQuery.prepare("SELECT password FROM users WHERE username = 'admin' AND password = :p");
    checkQuery.bindValue(":p", QString(hashedCurrent));

    if (checkQuery.exec() && checkQuery.next()) {
        QSqlQuery updateQuery;
        updateQuery.prepare("UPDATE users SET password = :p WHERE username = 'admin'");
        updateQuery.bindValue(":p", QString(hashedNew));

        if (updateQuery.exec()) {
            QMessageBox::information(this, "Success", "Password changed successfully!");
            m_currentPassInput->clear();
            m_newPassInput->clear();
        }
    } else {
        QMessageBox::warning(this, "Error", "Current password is incorrect!");
    }
}

void SettingsWidget::applyStyles() {
    this->setStyleSheet(
        // Force text colors to be dark (readable) even in dark mode
        "SettingsWidget { background-color: #2c3e50; }"
        "QFrame#card { background-color: white; border-radius: 10px; border: 1px solid #bdc3c7; }"
        "QLabel { color: #2c3e50; }"
        "QLabel#mainTitle { font-size: 24px; font-weight: bold; margin-bottom: 10px; }"
        "QLabel#sectionHeader { font-size: 16px; font-weight: bold; color: #7f8c8d; margin-top: 5px; }"
        "QLineEdit { padding: 12px; border: 2px solid #ecf0f1; border-radius: 6px; font-size: 14px; background: white; color: black; selection-background-color: #3498db; }"
        "QLineEdit:focus { border: 2px solid #3498db; }"
        "QPushButton { padding: 12px; background-color: #3498db; color: white; border-radius: 6px; font-weight: bold; border: none; font-size: 14px; }"
        "QPushButton:hover { background-color: #2980b9; }"
        "QPushButton#btnDanger { background-color: #e67e22; margin-top: 5px; }"
    );
}