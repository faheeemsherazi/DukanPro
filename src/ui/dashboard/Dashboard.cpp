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
#include <QSqlError>
#include <QDate>
#include <QDebug>
#include <QHeaderView>

Dashboard::Dashboard(QWidget *parent) : QWidget(parent) {
    setupUI();
    loadShopName();
    refreshStats();
}

void Dashboard::setupUI() {
    QHBoxLayout *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // --- SIDEBAR ---
    QWidget *sidebar = new QWidget(this);
    sidebar->setFixedWidth(250);
    sidebar->setStyleSheet("background-color: #2c3e50;");

    QVBoxLayout *sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(0, 20, 0, 20);
    sidebarLayout->setSpacing(10);

    m_appTitle = new QLabel("DukanPro", sidebar);
    m_appTitle->setAlignment(Qt::AlignCenter);
    m_appTitle->setStyleSheet("color: white; font-size: 24px; font-weight: bold; margin-bottom: 20px;");
    sidebarLayout->addWidget(m_appTitle);

    QPushButton *btnHome = createSidebarButton("📊 Dashboard");
    QPushButton *btnPos = createSidebarButton("🛒 Point of Sale");
    QPushButton *btnInventory = createSidebarButton("📦 Inventory");
    QPushButton *btnCustomers = createSidebarButton("👥 Customers");

    sidebarLayout->addWidget(btnHome);
    sidebarLayout->addWidget(btnPos);
    sidebarLayout->addWidget(btnInventory);
    sidebarLayout->addWidget(btnCustomers);
    sidebarLayout->addStretch();

    QPushButton *btnSettings = createSidebarButton("⚙ Settings");
    QPushButton *btnLogout = createSidebarButton("Log Out");
    btnLogout->setStyleSheet("text-align: left; padding: 15px; color: #e74c3c; font-weight: bold; border: none; font-size: 16px; margin-left: 20px;");

    sidebarLayout->addWidget(btnSettings);
    sidebarLayout->addWidget(btnLogout);

    // --- CONTENT ---
    QWidget *contentArea = new QWidget(this);
    contentArea->setStyleSheet("background-color: white;");
    QVBoxLayout *contentLayout = new QVBoxLayout(contentArea);
    contentLayout->setContentsMargins(0,0,0,0);

    // --- HOME PAGE ---
    QWidget *homePage = new QWidget(this);
    QVBoxLayout *homeLayout = new QVBoxLayout(homePage);
    homeLayout->setContentsMargins(30, 30, 30, 30);
    homeLayout->setSpacing(20);

    QLabel *lblWelcome = new QLabel("Dashboard Overview", homePage);
    lblWelcome->setStyleSheet("font-size: 22px; font-weight: bold; color: #34495e;");
    homeLayout->addWidget(lblWelcome);

    setupStatsGrid(homeLayout);

    QLabel *lblRecent = new QLabel("Recent Transactions", homePage);
    lblRecent->setStyleSheet("font-size: 18px; font-weight: bold; color: #34495e; margin-top: 10px;");
    homeLayout->addWidget(lblRecent);

    m_recentSalesTable = new QTableWidget(homePage);
    m_recentSalesTable->setColumnCount(4);
    m_recentSalesTable->setHorizontalHeaderLabels({"Invoice ID", "Time", "Customer", "Amount"});
    m_recentSalesTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_recentSalesTable->verticalHeader()->setVisible(false);
    m_recentSalesTable->setStyleSheet(
        "QTableWidget { border: 1px solid #bdc3c7; gridline-color: #ecf0f1; color: black; }"
        "QHeaderView::section { background-color: #34495e; color: white; padding: 8px; font-weight: bold; }"
    );
    homeLayout->addWidget(m_recentSalesTable);

    // --- STACKED WIDGET CREATION ---
    // We create them as variables first so we can connect signals!
    PosWidget *posWidget = new PosWidget(this);
    InventoryWidget *invWidget = new InventoryWidget(this);
    CustomerWidget *custWidget = new CustomerWidget(this);
    SettingsWidget *settWidget = new SettingsWidget(this);

    // --- THE SYNCHRONIZATION LOGIC (CRITICAL) ---
    // When POS says "Updated", tell Inventory to refresh
    connect(posWidget, &PosWidget::databaseUpdated, invWidget, &InventoryWidget::refresh);
    // When POS says "Updated", tell Customers to refresh
    connect(posWidget, &PosWidget::databaseUpdated, custWidget, &CustomerWidget::refresh);
    // When POS says "Updated", tell Dashboard Stats to refresh
    connect(posWidget, &PosWidget::databaseUpdated, this, &Dashboard::refreshStats);

    m_stack = new QStackedWidget(this);
    m_stack->addWidget(homePage);
    m_stack->addWidget(posWidget);
    m_stack->addWidget(invWidget);
    m_stack->addWidget(custWidget);
    m_stack->addWidget(settWidget);

    contentLayout->addWidget(m_stack);

    connect(btnHome, &QPushButton::clicked, [=](){ m_stack->setCurrentIndex(0); refreshStats(); });
    connect(btnPos, &QPushButton::clicked, [=](){ m_stack->setCurrentIndex(1); });
    connect(btnInventory, &QPushButton::clicked, [=](){ m_stack->setCurrentIndex(2); });
    connect(btnCustomers, &QPushButton::clicked, [=](){ m_stack->setCurrentIndex(3); });
    connect(btnSettings, &QPushButton::clicked, [=](){ m_stack->setCurrentIndex(4); });
    connect(btnLogout, &QPushButton::clicked, this, &QWidget::close);

    mainLayout->addWidget(sidebar);
    mainLayout->addWidget(contentArea);
}

void Dashboard::setupStatsGrid(QVBoxLayout *layout) {
    QHBoxLayout *gridLayout = new QHBoxLayout;
    gridLayout->setSpacing(20);

    auto createCard = [](QString title, QString color, QString value) -> QPair<QWidget*, QLabel*> {
        QWidget *card = new QWidget;
        card->setFixedSize(220, 120);
        card->setStyleSheet(QString("background-color: %1; border-radius: 8px;").arg(color));

        QVBoxLayout *l = new QVBoxLayout(card);
        QLabel *t = new QLabel(title, card);
        t->setStyleSheet("color: white; font-weight: bold; font-size: 14px;");
        QLabel *v = new QLabel(value, card);
        v->setStyleSheet("color: white; font-weight: bold; font-size: 28px;");
        v->setAlignment(Qt::AlignRight);

        l->addWidget(t);
        l->addStretch();
        l->addWidget(v);
        return {card, v};
    };

    auto c1 = createCard("Total Sales (Today)", "#2980b9", "Rs. 0");
    m_lblSalesToday = c1.second;
    gridLayout->addWidget(c1.first);

    auto c2 = createCard("Est. Profit (Today)", "#27ae60", "Rs. 0");
    m_lblProfitToday = c2.second;
    gridLayout->addWidget(c2.first);

    auto c3 = createCard("Total Market Udhaar", "#c0392b", "Rs. 0");
    m_lblTotalDebt = c3.second;
    gridLayout->addWidget(c3.first);

    auto c4 = createCard("Low Stock Items", "#e67e22", "0");
    m_lblLowStock = c4.second;
    gridLayout->addWidget(c4.first);

    gridLayout->addStretch();
    layout->addLayout(gridLayout);
}

void Dashboard::refreshStats() {
    QSqlQuery q;

    // 1. Sales Today
    double sales = 0;
    if(q.exec("SELECT SUM(total_amount) FROM sales WHERE date(timestamp) = date('now')")) {
        if(q.next()) sales = q.value(0).toDouble();
    }
    m_lblSalesToday->setText("Rs. " + QString::number(sales, 'f', 0));

    // 2. Profit (20% Estimate)
    m_lblProfitToday->setText("Rs. " + QString::number(sales * 0.20, 'f', 0) + "*");

    // 3. Total Market Udhaar
    double debt = 0;
    if(q.exec("SELECT SUM(total_debt) FROM customers")) {
        if(q.next()) debt = q.value(0).toDouble();
    }
    m_lblTotalDebt->setText("Rs. " + QString::number(debt, 'f', 0));

    // 4. Low Stock Count
    int lowStock = 0;
    if(q.exec("SELECT COUNT(*) FROM products WHERE stock_qty < 10")) {
        if(q.next()) lowStock = q.value(0).toInt();
    }
    m_lblLowStock->setText(QString::number(lowStock));

    // 5. Recent Transactions
    m_recentSalesTable->setRowCount(0);
    q.exec("SELECT id, timestamp, customer_id, total_amount FROM sales ORDER BY id DESC LIMIT 8");
    int row = 0;
    while(q.next()) {
        m_recentSalesTable->insertRow(row);
        int id = q.value(0).toInt();
        QString invId = QString("INV-%1").arg(id, 3, 10, QChar('0'));
        QString time = q.value(1).toString().split(" ").last();

        QString custName = "Walk-in";
        int cid = q.value(2).toInt();
        if(cid > 0) {
            QSqlQuery nq;
            nq.exec(QString("SELECT name FROM customers WHERE id=%1").arg(cid));
            if(nq.next()) custName = nq.value(0).toString();
        }

        m_recentSalesTable->setItem(row, 0, new QTableWidgetItem(invId));
        m_recentSalesTable->setItem(row, 1, new QTableWidgetItem(time));
        m_recentSalesTable->setItem(row, 2, new QTableWidgetItem(custName));
        m_recentSalesTable->setItem(row, 3, new QTableWidgetItem("Rs. " + q.value(3).toString()));
        row++;
    }
}

QPushButton* Dashboard::createSidebarButton(const QString &text) {
    QPushButton *btn = new QPushButton(text);
    btn->setCheckable(true);
    btn->setAutoExclusive(true);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setStyleSheet(
        "QPushButton { text-align: left; padding: 15px; color: #bdc3c7; border: none; font-size: 16px; }"
        "QPushButton:hover { background-color: #34495e; color: white; }"
        "QPushButton:checked { background-color: #27ae60; color: white; }"
    );
    return btn;
}

void Dashboard::updateAppTitle(const QString &newName) {
    m_appTitle->setText(newName);
}

void Dashboard::loadShopName() {
    QSqlQuery q("SELECT shop_name FROM settings WHERE id = 1");
    if (q.next()) m_appTitle->setText(q.value(0).toString());
}