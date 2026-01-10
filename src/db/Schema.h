#ifndef SCHEMA_H
#define SCHEMA_H

#include <QString>

namespace Schema {

    // 1. USERS (Admin & Staff)
    const QString TBL_USERS = R"(
        CREATE TABLE IF NOT EXISTS users (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            username TEXT UNIQUE NOT NULL,
            password_hash TEXT NOT NULL,
            role TEXT CHECK(role IN ('ADMIN', 'STAFF')) NOT NULL,
            full_name TEXT,
            is_active INTEGER DEFAULT 1
        );
    )";

    // 2. CUSTOMERS (Udhaar Tracking)
    const QString TBL_CUSTOMERS = R"(
        CREATE TABLE IF NOT EXISTS customers (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            mobile TEXT UNIQUE NOT NULL,  -- Primary ID
            name TEXT NOT NULL,
            email TEXT,
            address TEXT,
            credit_limit INTEGER DEFAULT 0,
            current_due INTEGER DEFAULT 0,  -- Total Debt
            created_at DATETIME DEFAULT CURRENT_TIMESTAMP
        );
    )";

    // 3. PRODUCTS
    const QString TBL_PRODUCTS = R"(
        CREATE TABLE IF NOT EXISTS products (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            name TEXT NOT NULL,
            barcode TEXT UNIQUE,
            category TEXT,
            cost_price INTEGER,
            sell_price INTEGER,
            stock_qty INTEGER DEFAULT 0
        );
    )";

    // 4. INVOICES (Sales)
    const QString TBL_INVOICES = R"(
        CREATE TABLE IF NOT EXISTS invoices (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            invoice_number TEXT UNIQUE NOT NULL,
            customer_id INTEGER,
            user_id INTEGER,
            total_amount INTEGER,
            amount_paid INTEGER,
            amount_due INTEGER,
            timestamp DATETIME DEFAULT CURRENT_TIMESTAMP,
            FOREIGN KEY(customer_id) REFERENCES customers(id)
        );
    )";

    // 5. INVOICE ITEMS
    const QString TBL_INVOICE_ITEMS = R"(
        CREATE TABLE IF NOT EXISTS invoice_items (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            invoice_id INTEGER,
            product_id INTEGER,
            qty INTEGER,
            subtotal INTEGER,
            FOREIGN KEY(invoice_id) REFERENCES invoices(id)
        );
    )";

    // 6. PAYMENTS (Recovering Debt)
    const QString TBL_PAYMENTS = R"(
        CREATE TABLE IF NOT EXISTS due_payments (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            customer_id INTEGER NOT NULL,
            amount INTEGER NOT NULL,
            method TEXT, -- Cash, JazzCash, EasyPaisa
            reference_id TEXT,
            timestamp DATETIME DEFAULT CURRENT_TIMESTAMP,
            FOREIGN KEY(customer_id) REFERENCES customers(id)
        );
    )";

    // 7. REMINDER LOGS (Prevent Spamming)
    const QString TBL_REMINDER_LOGS = R"(
        CREATE TABLE IF NOT EXISTS reminder_logs (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            customer_id INTEGER,
            message_type TEXT, -- 'EMAIL' or 'SMS'
            sent_at DATETIME DEFAULT CURRENT_TIMESTAMP,
            status TEXT
        );
    )";

    // 8. SYSTEM SETTINGS (NEW: For SMS/Email Configs)
    // Admin will save their API Keys here via the UI.
    const QString TBL_SETTINGS = R"(
        CREATE TABLE IF NOT EXISTS system_settings (
            setting_key TEXT PRIMARY KEY,
            setting_value TEXT
        );
    )";
}

#endif // SCHEMA_H