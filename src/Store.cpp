#include <QApplication>
#include <QMessageBox>
#include "ui/login/LoginDialog.h"
#include "ui/dashboard/Dashboard.h"
#include "db/DatabaseManager.h"
#include "db/Backup.h"

int runStore(QApplication &app) {
    app.setApplicationName("DukanPro");
    app.setStyle("Fusion");
    app.setStyleSheet(R"(
        QWidget { font: 14px "DejaVu Sans"; color:#192e35; }
        QMainWindow, QDialog, QWidget#canvas { background:#f2f5f6; }
        QFrame#panel { background:white; border:1px solid #dce5e6; border-radius:14px; }
        QLabel {background:transparent;}
        QLabel#title {font-size:25px; font-weight:700;}
        QLabel#heading {font-size:17px; font-weight:700;}
        QLabel#hint {color:#597078; font-size:13px;}
        QPushButton {background:white; border:1px solid #cfdddd; padding:10px 14px; border-radius:8px; font-weight:600;}
        QPushButton:hover {background:#e4f6f1; border-color:#41a58f;}
        QPushButton:pressed {background:#bfebdf;}
        QPushButton#primary, QPushButton#btnConfirm:enabled {background:#087b65; border:none; color:white; padding:13px 18px;}
        QPushButton#primary:hover {background:#056252;}
        QPushButton:disabled {color:#89999b; background:#e9eeee;}
        QLineEdit,QComboBox,QDateEdit,QSpinBox,QDoubleSpinBox {background:white; border:1px solid #cedadc; border-radius:8px; padding:10px;}
        QLineEdit:focus {border:1px solid #078774;}
        QTableWidget {background:white; alternate-background-color:#f7faf9; border:none; selection-background-color:#cef2e7; selection-color:#064738;}
        QTableWidget::item {padding:5px; border-bottom:1px solid #edf1f2;}
        QHeaderView::section {background:#edf3f3;color:#486269;border:0;padding:10px;font-weight:600;text-align:left;}
        QFrame#rail {background:#102e35;}
        #rail QLabel {color:#a7c5c7;}
        #rail QPushButton {background:transparent; color:#cee1e3; border:0; text-align:left; padding:14px;}
        #rail QPushButton:hover {background:#21464c;}
        #rail QPushButton:checked {background:#9cebd2; color:#103932;}
    )");
    auto &db = DatabaseManager::instance();
    if (!db.openDatabase()) {
        QMessageBox::critical(nullptr,"DukanPro","Cannot open the store database. Check its path and permissions.");
        return 1;
    }
    db.initTables();
    LoginDialog login;
    if (login.exec() != QDialog::Accepted) return 0;
    Dashboard dashboard;
    dashboard.resize(1280,800);
    dashboard.show();
    Backup::startTimer();
    return app.exec();
}
