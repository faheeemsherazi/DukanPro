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
        dbPath = "/home/faheem/.local/share/DukanPro/dukan.db";
    }

    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setDatabaseName(dbPath);

    if (!m_db.open()) {
        qDebug() << "Error: Connection failed: " << m_db.lastError().text();
        return false;
    }

    // Print success message
    QFile dbFile(dbPath);
    qDebug() << "------------------------------------------------";
    qDebug() << "SUCCESS! CONNECTED TO RECOVERED DATA.";
    qDebug() << "Database Path:" << dbPath;
    qDebug() << "File Size:" << dbFile.size() << "bytes"; // Should be around 45056
    qDebug() << "------------------------------------------------";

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
}