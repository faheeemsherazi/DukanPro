#include "db/Passwords.h"
#include "db/Backup.h"
#include <QFileDialog>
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
    card->setObjectName("panel");
    card->setMaximumWidth(560);

    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setSpacing(10);
    layout->setContentsMargins(40, 40, 40, 40);

    // Header
    QLabel *mainTitle = new QLabel("Store preferences", card);
    mainTitle->setObjectName("heading");
    mainTitle->setAlignment(Qt::AlignCenter);
    layout->addWidget(mainTitle);

    // Shop Details
    QLabel *lblShop = new QLabel("Shop details", card);
    lblShop->setObjectName("hint");

    m_shopNameInput = new QLineEdit(card);
    m_shopNameInput->setPlaceholderText("Shop Name");

    m_shopPhoneInput = new QLineEdit(card);
    m_shopPhoneInput->setPlaceholderText("Shop Contact Number");

    m_btnSaveDetails = new QPushButton("Save Details", card);
    m_btnSaveDetails->setObjectName("primary");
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
    QLabel *lblSec = new QLabel("Administrator password", card);
    lblSec->setObjectName("hint");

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
    auto recovery = new QPushButton("Backup && recovery", card);
    layout->addWidget(recovery);
    connect(recovery, &QPushButton::clicked, this, [this] {
        QMessageBox options(this);
        options.setWindowTitle("Backup and recovery");
        options.setTextFormat(Qt::PlainText);
        options.setText(Backup::folder().isEmpty() ? "Hourly backups off" :
            "Hourly backups while signed in to " + Backup::folder());
        options.setInformativeText("Choose a private cloud-synced folder for offsite recovery. "
            "Snapshots include all customer and login data, unencrypted. Your sync app handles uploads. "
            "Remove old copies when needed. To recover, close DukanPro and copy a trusted snapshot "
            "as dukan.db at the path below in an empty data folder.\n" +
            QSqlDatabase::database().databaseName());
        auto choose = options.addButton("Choose folder", QMessageBox::ActionRole);
        auto save = options.addButton("Back up now", QMessageBox::ActionRole);
        auto off = options.addButton("Turn off", QMessageBox::ActionRole);
        options.addButton(QMessageBox::Close);
        options.exec();
        if (options.clickedButton() == choose) {
            auto path = QFileDialog::getExistingDirectory(this, "Private backup folder");
            if (path.isEmpty()) return;
            Backup::setFolder(path);
            Backup::run(true);
        } else if (options.clickedButton() == save) Backup::run(true);
        else if (options.clickedButton() == off) Backup::setFolder({});
    });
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

    if (newPass.size() < 10) {
         QMessageBox::warning(this, "Error", "Use at least 10 characters.");
         return;
    }

    QSqlQuery checkQuery("SELECT password FROM users WHERE username='admin'");
    if (checkQuery.next() && Passwords::matches(currentPass,checkQuery.value(0).toString())) {
        QSqlQuery updateQuery;
        updateQuery.prepare("UPDATE users SET password = ? WHERE username = 'admin'");
        updateQuery.addBindValue(Passwords::encode(newPass));
        if (!updateQuery.exec()) {
            QMessageBox::warning(this,"Security","Unable to update password.");
            return;
        }
        m_currentPassInput->clear();
        m_newPassInput->clear();
        QMessageBox::information(this,"Security","Password changed.");
    } else {
        QMessageBox::warning(this,"Security","Incorrect current password.");
    }
}
