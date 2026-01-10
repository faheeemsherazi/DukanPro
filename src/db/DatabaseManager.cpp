#include "DatabaseManager.h"
#include "Schema.h"

DatabaseManager& DatabaseManager::instance() {
    static DatabaseManager instance;
    return instance;
}

DatabaseManager::DatabaseManager() {}

bool DatabaseManager::connect() {
    if (QSqlDatabase::contains("qt_sql_default_connection")) {
        m_db = QSqlDatabase::database("qt_sql_default_connection");
    } else {
        m_db = QSqlDatabase::addDatabase("QSQLITE");
        // Save to AppData so it persists
        QString path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QDir dir(path);
        if (!dir.exists()) dir.mkpath(".");

        QString dbPath = path + "/dukan_pro_v2.db";
        m_db.setDatabaseName(dbPath);
        qDebug() << "DB Path:" << dbPath;
    }

    if (!m_db.open()) {
        qDebug() << "Connection Error:" << m_db.lastError().text();
        return false;
    }

    // Enable Foreign Keys
    QSqlQuery query;
    query.exec("PRAGMA foreign_keys = ON;");

    return true;
}

bool DatabaseManager::initTables() {
    // List of all tables including SMS Settings
    QStringList tables = {
        Schema::TBL_USERS, Schema::TBL_CUSTOMERS, Schema::TBL_PRODUCTS,
        Schema::TBL_INVOICES, Schema::TBL_INVOICE_ITEMS, Schema::TBL_PAYMENTS,
        Schema::TBL_REMINDER_LOGS, Schema::TBL_SETTINGS
    };

    QSqlQuery query;
    for (const QString& sql : tables) {
        if (!query.exec(sql)) {
            qDebug() << "Table Error:" << query.lastError().text();
            return false;
        }
    }

    // Create Default Admin
    query.exec("SELECT count(*) FROM users");
    if (query.next() && query.value(0).toInt() == 0) {
        // Default: admin / 12345
        query.exec("INSERT INTO users (username, password_hash, role, full_name) "
                   "VALUES ('admin', '12345', 'ADMIN', 'Shop Owner')");
        qDebug() << "Default Admin Created";
    }
    return true;
}