#include <QApplication>
#include "ui/login/LoginDialog.h"
#include "ui/dashboard/Dashboard.h"
#include "db/DatabaseManager.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    // 1. Initialize Database
    DatabaseManager::instance();

    // 2. Show Login Screen
    LoginDialog login;
    if (login.exec() == QDialog::Accepted) {

        // 3. If Login Success, Show Dashboard
        // FIXED: Removed the argument (login.getUsername()) because
        // Dashboard now loads its own details from the database.
        Dashboard dashboard;

        // Set window title and maximize
        dashboard.setWindowTitle("DukanPro - Shop Management System");
        dashboard.showMaximized();

        return app.exec();
    }

    return 0;
}