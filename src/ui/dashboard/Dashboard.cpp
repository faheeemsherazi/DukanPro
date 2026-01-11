#include "Dashboard.h"
#include "../pos/PosWidget.h"
#include "../inventory/InventoryWidget.h"
#include "../inventory/CustomerWidget.h"
#include "../settings/SettingsWidget.h"
#include "../../db/DatabaseManager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QSqlQuery>

Dashboard::Dashboard(QWidget *parent) : QWidget(parent) {
    setupUI();
    loadShopName();
}

void Dashboard::setupUI() {
    QHBoxLayout *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // --- SIDEBAR ---
    QWidget *sidebar = new QWidget(this);
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(250);
    sidebar->setStyleSheet("background-color: #2c3e50;");

    QVBoxLayout *sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(0, 20, 0, 20);
    sidebarLayout->setSpacing(10);

    // Sidebar Title
    m_appTitle = new QLabel("DukanPro", sidebar);
    m_appTitle->setAlignment(Qt::AlignCenter);
    m_appTitle->setStyleSheet("color: white; font-size: 24px; font-weight: bold; margin-bottom: 20px;");
    sidebarLayout->addWidget(m_appTitle);

    // Buttons
    QPushButton *btnPos = createSidebarButton("Point of Sale");
    QPushButton *btnInventory = createSidebarButton("Inventory");
    QPushButton *btnCustomers = createSidebarButton("Customers / Udhaar");

    // Add spacer
    sidebarLayout->addWidget(btnPos);
    sidebarLayout->addWidget(btnInventory);
    sidebarLayout->addWidget(btnCustomers);
    sidebarLayout->addStretch();

    // Settings & Logout
    QPushButton *btnSettings = createSidebarButton("⚙ Settings");
    QPushButton *btnLogout = createSidebarButton("Log Out");
    btnLogout->setStyleSheet("text-align: left; padding: 15px; color: #e74c3c; font-weight: bold; border: none; font-size: 16px; margin-left: 20px;");
    btnLogout->setCursor(Qt::PointingHandCursor);

    sidebarLayout->addWidget(btnSettings);
    sidebarLayout->addWidget(btnLogout);

    // --- MAIN CONTENT AREA ---
    m_stack = new QStackedWidget(this);

    // Create Pages
    PosWidget *posPage = new PosWidget(this);
    InventoryWidget *invPage = new InventoryWidget(this);
    CustomerWidget *custPage = new CustomerWidget(this);
    SettingsWidget *settingsPage = new SettingsWidget(this);

    // Add to Stack (Index 0, 1, 2, 3)
    m_stack->addWidget(posPage);     // 0
    m_stack->addWidget(invPage);     // 1
    m_stack->addWidget(custPage);    // 2
    m_stack->addWidget(settingsPage);// 3

    // CONNECT BUTTONS
    connect(btnPos, &QPushButton::clicked, [=](){ m_stack->setCurrentIndex(0); });
    connect(btnInventory, &QPushButton::clicked, [=](){ m_stack->setCurrentIndex(1); });

    connect(btnCustomers, &QPushButton::clicked, [=](){
        m_stack->setCurrentIndex(2);
        custPage->refresh(); // REFRESH DATA (Fixes issue)
    });

    connect(btnSettings, &QPushButton::clicked, [=](){
        m_stack->setCurrentIndex(3);
        settingsPage->refresh();
    });

    // Connect Title Update Signal
    connect(settingsPage, &SettingsWidget::shopDetailsUpdated, this, &Dashboard::updateAppTitle);

    // Logout
    connect(btnLogout, &QPushButton::clicked, this, &QWidget::close);

    mainLayout->addWidget(sidebar);
    mainLayout->addWidget(m_stack);
}

QPushButton* Dashboard::createSidebarButton(const QString &text) {
    QPushButton *btn = new QPushButton(text);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setStyleSheet(
        "QPushButton { text-align: left; padding: 15px 20px; color: #bdc3c7; border: none; font-size: 16px; }"
        "QPushButton:hover { background-color: #34495e; color: white; }"
        "QPushButton:checked { background-color: #27ae60; color: white; }"
    );
    btn->setCheckable(true);
    btn->setAutoExclusive(true);
    return btn;
}

void Dashboard::updateAppTitle(const QString &newName) {
    m_appTitle->setText(newName);
}

void Dashboard::loadShopName() {
    QSqlQuery q("SELECT shop_name FROM settings WHERE id = 1");
    if (q.next()) {
        m_appTitle->setText(q.value(0).toString());
    }
}