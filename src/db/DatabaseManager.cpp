#include <QSqlRecord>
#include <QDir>
#include <QStandardPaths>
#include <QFileInfo>
#include "DatabaseManager.h"
#include <QDebug>
#include <QSqlQuery>
#include <QSqlError>
#include <QFile>

DatabaseManager& DatabaseManager::instance() {
    static DatabaseManager instance;
    return instance;
}

DatabaseManager::DatabaseManager() {
    // Constructor
}

DatabaseManager::~DatabaseManager() {
    if (m_db.isOpen()) {
        m_db.close();
    }
}

bool DatabaseManager::openDatabase() {
    // A recovery copy must already exist. Never silently create an empty restore.
    QString dbPath = qEnvironmentVariable("DUKANPRO_RESTORE_DB");
    if (!dbPath.isEmpty()) {
        if (!QFileInfo(dbPath).isFile()) {
            qWarning() << "Recovery database not found";
            return false;
        }
    } else {
        const QString legacy = "/home/faheem/.local/share/DukanPro/dukan.db";
        QDir dir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation));
        if (!dir.mkpath(".")) return false;
        dbPath = QFileInfo::exists(legacy) ? legacy : dir.filePath("dukan.db");
    }

    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setDatabaseName(dbPath);

    if (!m_db.open()) {
        qDebug() << "Error: Connection failed: " << m_db.lastError().text();
        return false;
    }

    return true;
}

void DatabaseManager::initTables() {
    // (Keep your existing initTables code here - no changes needed)
    QSqlQuery query;
    query.exec("CREATE TABLE IF NOT EXISTS settings (id INTEGER PRIMARY KEY AUTOINCREMENT, shop_name TEXT, address TEXT, phone TEXT)");
    query.exec("CREATE TABLE IF NOT EXISTS users (id INTEGER PRIMARY KEY AUTOINCREMENT, username TEXT UNIQUE, password TEXT, role TEXT)");
    query.exec("CREATE TABLE IF NOT EXISTS products (barcode TEXT PRIMARY KEY, name TEXT, cost_price REAL, sell_price REAL, stock_qty INTEGER)");
    query.exec("CREATE TABLE IF NOT EXISTS customers (id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT, phone TEXT, email TEXT, total_debt REAL DEFAULT 0, last_payment_date DATETIME)");
    query.exec("CREATE TABLE IF NOT EXISTS sales (id INTEGER PRIMARY KEY AUTOINCREMENT, timestamp DATETIME, customer_id INTEGER, total_amount REAL, paid_amount REAL, payment_mode TEXT)");
    query.exec("CREATE TABLE IF NOT EXISTS sale_items (id INTEGER PRIMARY KEY AUTOINCREMENT, sale_id INTEGER, product_id TEXT, product_name TEXT, qty INTEGER, price REAL, subtotal REAL)");
    if (!m_db.record("settings").contains("shop_phone"))
        query.exec("ALTER TABLE settings ADD COLUMN shop_phone TEXT");
    query.exec("CREATE TABLE IF NOT EXISTS cash_returns(original INTEGER PRIMARY KEY,refund INTEGER UNIQUE NOT NULL,reason TEXT NOT NULL)");
    query.exec("CREATE TABLE IF NOT EXISTS split_tenders(sale_id INTEGER PRIMARY KEY, cash_cents INTEGER NOT NULL, card_cents INTEGER NOT NULL)");
    query.exec("INSERT OR IGNORE INTO settings(id,shop_name) VALUES(1,'DukanPro')");
    query.exec("CREATE TABLE IF NOT EXISTS held_orders(id INTEGER PRIMARY KEY, created TEXT DEFAULT CURRENT_TIMESTAMP, customer INTEGER, label TEXT, cart BLOB)");
    query.exec("CREATE INDEX IF NOT EXISTS sales_time ON sales(timestamp)");
    query.exec("CREATE INDEX IF NOT EXISTS lines_sale ON sale_items(sale_id)");
}
