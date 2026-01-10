#include <QApplication>
#include "db/DatabaseManager.h"
#include <QLabel>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    // Initialize Database
    bool dbStatus = false;
    if (DatabaseManager::instance().connect() && DatabaseManager::instance().initTables()) {
        dbStatus = true;
    }

    // Show Status Window
    QLabel window;
    window.resize(400, 200);
    window.setAlignment(Qt::AlignCenter);

    if (dbStatus) {
        window.setText("DukanPro System V2\n[SMS/Email Ready]\nDatabase: CONNECTED");
        window.setStyleSheet("color: green; font-size: 18px; font-weight: bold;");
    } else {
        window.setText("ERROR: Database Failed");
        window.setStyleSheet("color: red; font-size: 18px; font-weight: bold;");
    }
    window.show();

    return app.exec();
}