#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

class DatabaseManager {
public:
    static DatabaseManager& instance();

    // --- FIX: These are now PUBLIC so main.cpp can access them ---
    bool openDatabase();
    void initTables();

private:
    DatabaseManager(); // Private Constructor (Singleton Pattern)
    ~DatabaseManager();

    QSqlDatabase m_db;
};

#endif // DATABASEMANAGER_H