#include <QApplication>
#include <QStyleFactory>
#include <QPalette>
#include "ui/login/LoginDialog.h"
#include "ui/dashboard/Dashboard.h"
#include "db/DatabaseManager.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    // --- 1. FORCE LIGHT THEME (The Nuclear Fix) ---
    // This tells the app to ignore Linux Dark Mode settings
    app.setStyle(QStyleFactory::create("Fusion"));

    QPalette p = app.palette();
    p.setColor(QPalette::Window, QColor(255, 255, 255));      // Background: White
    p.setColor(QPalette::WindowText, QColor(0, 0, 0));        // Text: Black
    p.setColor(QPalette::Base, QColor(255, 255, 255));        // Input/Table BG: White
    p.setColor(QPalette::AlternateBase, QColor(245, 245, 245)); // Alt Rows: Light Grey
    p.setColor(QPalette::ToolTipBase, QColor(255, 255, 255));
    p.setColor(QPalette::ToolTipText, QColor(0, 0, 0));
    p.setColor(QPalette::Text, QColor(0, 0, 0));              // Text inside inputs: Black
    p.setColor(QPalette::Button, QColor(240, 240, 240));      // Buttons: Light Grey
    p.setColor(QPalette::ButtonText, QColor(0, 0, 0));        // Button Text: Black
    p.setColor(QPalette::BrightText, QColor(255, 0, 0));      // Errors: Red
    p.setColor(QPalette::Link, QColor(42, 130, 218));         // Links: Blue
    p.setColor(QPalette::Highlight, QColor(42, 130, 218));    // Highlight: Blue
    p.setColor(QPalette::HighlightedText, QColor(255, 255, 255)); // Highlight Text: White

    app.setPalette(p);
    // -------------------------------------------------

    // 2. Initialize Database
    DatabaseManager::instance();

    // 3. Show Login Screen
    LoginDialog login;
    if (login.exec() == QDialog::Accepted) {

        // 4. Show Dashboard
        Dashboard *dashboard = new Dashboard();
        dashboard->setWindowTitle("DukanPro - Shop Management System");
        dashboard->showMaximized();

        return app.exec();
    }

    return 0;
}