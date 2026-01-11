#include "Dashboard.h"
#include "../inventory/InventoryWidget.h"
#include "../pos/PosWidget.h"
#include <QHBoxLayout>
#include <QDate>
#include <QMessageBox>

Dashboard::Dashboard(const QString &username, QWidget *parent)
    : QMainWindow(parent) {

    setupUI(username);
    applyStyles();
}

void Dashboard::setupUI(const QString &username) {
    this->resize(1280, 800);
    this->setWindowTitle("DukanPro - Shop Management System");

    m_centralWidget = new QWidget(this);
    setCentralWidget(m_centralWidget);

    QHBoxLayout *mainLayout = new QHBoxLayout(m_centralWidget);
    mainLayout->setSpacing(0);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    // --- SIDEBAR ---
    QWidget *sidebar = new QWidget(this);
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(260);

    QVBoxLayout *sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setSpacing(15);
    sidebarLayout->setContentsMargins(20, 40, 20, 20);

    QLabel *brandLabel = new QLabel("DukanPro", this);
    brandLabel->setStyleSheet("color: white; font-size: 26px; font-weight: bold; margin-bottom: 30px;");
    brandLabel->setAlignment(Qt::AlignCenter);
    sidebarLayout->addWidget(brandLabel);

    QPushButton *btnPos = createNavButton("Point of Sale");
    QPushButton *btnInventory = createNavButton("Inventory");
    QPushButton *btnCustomers = createNavButton("Customers / Udhaar");
    QPushButton *btnReports = createNavButton("Reports");

    sidebarLayout->addWidget(btnPos);
    sidebarLayout->addWidget(btnInventory);
    sidebarLayout->addWidget(btnCustomers);
    sidebarLayout->addWidget(btnReports);

    sidebarLayout->addStretch();

    QPushButton *btnLogout = createNavButton("Logout");
    btnLogout->setStyleSheet("background-color: #c0392b; color: white; border-radius: 5px; padding: 10px;");
    connect(btnLogout, &QPushButton::clicked, this, &Dashboard::onLogoutClicked);
    sidebarLayout->addWidget(btnLogout);

    // --- CONTENT AREA ---
    QWidget *contentArea = new QWidget(this);
    QVBoxLayout *contentLayout = new QVBoxLayout(contentArea);
    contentLayout->setContentsMargins(0,0,0,0);

    QWidget *header = new QWidget(this);
    header->setFixedHeight(70);
    header->setStyleSheet("background-color: white; border-bottom: 2px solid #eee;");

    QHBoxLayout *headerLayout = new QHBoxLayout(header);
    m_titleLabel = new QLabel("Point of Sale", this);
    m_titleLabel->setStyleSheet("font-size: 20px; font-weight: bold; color: #333; margin-left: 20px;");

    m_userLabel = new QLabel(username + " | " + QDate::currentDate().toString("ddd dd MMM"), this);
    m_userLabel->setStyleSheet("color: #000000; font-size: 14px; font-weight: bold; margin-right: 20px;");

    headerLayout->addWidget(m_titleLabel);
    headerLayout->addStretch();
    headerLayout->addWidget(m_userLabel);

    m_mainStack = new QStackedWidget(this);

    PosWidget *pagePos = new PosWidget(this);
    InventoryWidget *pageInventory = new InventoryWidget(this);

    m_mainStack->addWidget(pagePos);       // Index 0
    m_mainStack->addWidget(pageInventory); // Index 1

    contentLayout->addWidget(header);
    contentLayout->addWidget(m_mainStack);

    mainLayout->addWidget(sidebar);
    mainLayout->addWidget(contentArea);

    connect(btnPos, &QPushButton::clicked, this, &Dashboard::showPosScreen);
    connect(btnInventory, &QPushButton::clicked, this, &Dashboard::showInventoryScreen);

    btnPos->setChecked(true);
}

QPushButton* Dashboard::createNavButton(const QString &text) {
    QPushButton *btn = new QPushButton(text, this);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setCheckable(true);
    btn->setFixedHeight(50);
    return btn;
}

void Dashboard::showPosScreen() {
    m_mainStack->setCurrentIndex(0);
    m_titleLabel->setText("Point of Sale");

    // --- THIS FIXES THE EMPTY SCREEN ---
    PosWidget* widget = qobject_cast<PosWidget*>(m_mainStack->widget(0));
    if (widget) {
        widget->refresh(); // Force reload products!
    }
}

void Dashboard::showInventoryScreen() {
    m_mainStack->setCurrentIndex(1);
    m_titleLabel->setText("Inventory Management");

    InventoryWidget* widget = qobject_cast<InventoryWidget*>(m_mainStack->widget(1));
    if (widget) {
        widget->loadData();
    }
}

void Dashboard::onLogoutClicked() {
    this->close();
}

void Dashboard::applyStyles() {
    this->setStyleSheet(
        "QWidget#sidebar { background-color: #2c3e50; }"
        "QPushButton { color: #bdc3c7; background: transparent; border: none; text-align: left; padding-left: 20px; font-size: 16px; }"
        "QPushButton:hover { background-color: #34495e; color: white; }"
        "QPushButton:checked { background-color: #2da44e; color: white; font-weight: bold; border-right: 5px solid white; }"
    );
}