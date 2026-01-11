#include <QApplication>
#include "ui/login/LoginDialog.h"
#include "ui/dashboard/Dashboard.h"
#include "db/DatabaseManager.h"
#include <QMessageBox>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    // 1. Initialize Database
    // We just access the instance() and it automatically connects & initializes tables!
    if (!DatabaseManager::instance().isOpen()) {
        QMessageBox::critical(nullptr, "Database Error", "Could not connect to the database.");
        return -1;
    }

    // 2. Show Login Screen
    LoginDialog login;
    if (login.exec() == QDialog::Accepted) {
        // 3. If Login Success, Show Dashboard
        Dashboard dashboard(login.getUsername());
        dashboard.show();
        return app.exec();
    }

    return 0;
}