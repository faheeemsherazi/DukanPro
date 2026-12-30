#include "db/Backup.h"
#include <QApplication>
#include "ui/login/LoginDialog.h"
#include "ui/dashboard/Dashboard.h"
#include "db/DatabaseManager.h"

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);

    // We keep this line so the app doesn't crash or give red errors.
    if (!DatabaseManager::instance().openDatabase()) {
        return -1;
    }

    DatabaseManager::instance().initTables();

    // --- 2. NO STYLING ---
    // I have removed all the "setStyleSheet" code.
    // The app will look native (classic) again.

    // --- 3. SHOW LOGIN ---
    LoginDialog login;
    if (login.exec() == QDialog::Accepted) {
        Dashboard *dashboard = new Dashboard();
        dashboard->resize(1280, 800);
        dashboard->show();
        Backup::startTimer();
        return a.exec();
    }

    return 0;
}