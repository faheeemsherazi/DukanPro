#include "DatabaseManager.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QStandardPaths>
#include <QDir>

DatabaseManager& DatabaseManager::instance() {
    static DatabaseManager instance;
    return instance;
}

DatabaseManager::DatabaseManager() {
    QString dbLocation = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir dir(dbLocation);
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    QString dbPath = dbLocation + "/dukan.db";
    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setDatabaseName(dbPath);

    if (!m_db.open()) {
        qDebug() << "Error: Connection failed -" << m_db.lastError();
    } else {
        qDebug() << "Database connected at:" << dbPath;
        initTables();
    }
}

void DatabaseManager::initTables() {
    QSqlQuery query;

    // 1. Users Table
    // (Stores login info for shopkeepers)
    query.exec("CREATE TABLE IF NOT EXISTS users ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "username TEXT UNIQUE, "
               "password TEXT, "
               "role TEXT)");

    // Default Admin (Password: 12345)
    query.exec("INSERT OR IGNORE INTO users (username, password, role) "
               "VALUES ('admin', '5994471abb01112afcc18159f6cc74b4f511b99806da59b3caf5a9c173cacfc5', 'admin')");

    // 2. Products Table
    // (Stores Inventory)
    query.exec("CREATE TABLE IF NOT EXISTS products ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "barcode TEXT UNIQUE, "
               "name TEXT, "
               "cost_price REAL, "
               "sell_price REAL, "
               "stock_qty INTEGER)");

    // 3. Customers Table (UPDATED for Module 7)
    // Now tracks when they last paid and when debt started (for future SMS features)
    query.exec("CREATE TABLE IF NOT EXISTS customers ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "name TEXT NOT NULL, "
               "phone TEXT, "
               "email TEXT, "
               "total_debt REAL DEFAULT 0, "
               "created_at DATETIME DEFAULT CURRENT_TIMESTAMP, "
               "last_payment_date TEXT, "
               "debt_start_date TEXT)");

    // 4. Sales Table (The Head Log - UPDATED)
    // Now stores Invoice ID, Paid Amount, and Mode (Cash/Online)
    query.exec("CREATE TABLE IF NOT EXISTS sales ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "invoice_id TEXT UNIQUE, " // e.g. INV-2026-1001
               "customer_id INTEGER, "
               "total_amount REAL, "
               "paid_amount REAL, "       // How much cash they gave
               "payment_mode TEXT, "      // Cash, EasyPaisa, etc.
               "timestamp TEXT)");        // Exact Date & Time

    // 5. Sale Items Table (The Shopping List - NEW)
    // Stores exactly what items were in the bag for that invoice
    query.exec("CREATE TABLE IF NOT EXISTS sale_items ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "sale_id INTEGER, "
               "product_id INTEGER, "
               "product_name TEXT, "
               "qty INTEGER, "
               "price REAL, "
               "subtotal REAL)");
    // 6. Settings Table (Stores Shop Name & Contact)
    query.exec("CREATE TABLE IF NOT EXISTS settings ("
               "id INTEGER PRIMARY KEY CHECK (id = 1), "
               "shop_name TEXT, "
               "shop_phone TEXT)");

    // Insert default settings if empty (Default: DukanPro)
    query.exec("INSERT OR IGNORE INTO settings (id, shop_name, shop_phone) "
               "VALUES (1, 'DukanPro', '0300-1234567')");
}

bool DatabaseManager::isOpen() const {
    return m_db.isOpen();
}