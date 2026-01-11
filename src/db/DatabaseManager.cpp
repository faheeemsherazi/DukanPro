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

    // 1. Users
    query.exec("CREATE TABLE IF NOT EXISTS users ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "username TEXT UNIQUE, "
               "password TEXT, "
               "role TEXT)");

    query.exec("INSERT OR IGNORE INTO users (username, password, role) "
               "VALUES ('admin', '5994471abb01112afcc18159f6cc74b4f511b99806da59b3caf5a9c173cacfc5', 'admin')");

    // 2. Products
    query.exec("CREATE TABLE IF NOT EXISTS products ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "barcode TEXT UNIQUE, "
               "name TEXT, "
               "cost_price REAL, "
               "sell_price REAL, "
               "stock_qty INTEGER)");

    // 3. Customers
    query.exec("CREATE TABLE IF NOT EXISTS customers ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "name TEXT NOT NULL, "
               "phone TEXT, "
               "email TEXT, "
               "total_debt REAL DEFAULT 0, "
               "created_at DATETIME DEFAULT CURRENT_TIMESTAMP)");

    // 4. Sales
    query.exec("CREATE TABLE IF NOT EXISTS sales ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "customer_id INTEGER, "
               "total_amount REAL, "
               "date DATETIME DEFAULT CURRENT_TIMESTAMP)");
}

bool DatabaseManager::isOpen() const {
    return m_db.isOpen();
}