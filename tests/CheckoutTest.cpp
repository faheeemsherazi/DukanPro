#include "db/Backup.h"
#include "ui/pos/PaymentDialog.h"
#include <QApplication>
#include <QTemporaryDir>
#include <QSqlQuery>
#include <QTimer>
#include <QMessageBox>
#include <QSettings>

int main(int argc, char **argv) {
    QTemporaryDir dir;
    if (!dir.isValid()) return 1;
    qputenv("XDG_CONFIG_HOME", dir.path().toUtf8());
    QApplication app(argc, argv);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, dir.path());
    auto db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName(dir.filePath("source.db"));
    if (!db.open()) return 2;
    QSqlQuery q;
    if (!q.exec("CREATE TABLE settings(id INTEGER, shop_name TEXT)") ||
        !q.exec("INSERT INTO settings VALUES(1,'Store')")) return 3;
    PaymentDialog dialog(10.25, 0, "Guest", 0);
    auto mode = dialog.findChild<QComboBox*>();
    auto amount = dialog.findChild<QLineEdit*>();
    auto record = dialog.findChild<QPushButton*>("btnConfirm");
    amount->setText("12");
    if (!record->isEnabled()) return 4;
    mode->setCurrentText("Card");
    if (record->isEnabled()) return 5;
    amount->setText("10.24");
    if (record->isEnabled()) return 6;
    amount->setText("10.25");
    if (!record->isEnabled()) return 7;
    for (auto answer : {QMessageBox::No, QMessageBox::Yes}) {
        QTimer::singleShot(0, [answer] {
            auto box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (box) box->button(answer)->click();
        });
        record->click();
        if (dialog.result() != (answer == QMessageBox::Yes)) return 8;
    }
    Backup::setFolder(dir.path());
    Backup::run();
    QTimer poll;
    QObject::connect(&poll, &QTimer::timeout, [&] {
        auto files = QDir(dir.path()).entryList({"DukanPro-*.db"});
        if (files.isEmpty()) return;
        auto copy = QSqlDatabase::addDatabase("QSQLITE", "restored");
        copy.setDatabaseName(dir.filePath(files.first()));
        if (!copy.open()) return app.exit(9);
        QSqlQuery restored(copy);
        app.exit(restored.exec("PRAGMA integrity_check") && restored.next() &&
                 restored.value(0) == "ok" && restored.exec("SELECT shop_name FROM settings") &&
                 restored.next() && restored.value(0) == "Store" ? 0 : 10);
    });
    poll.start(100);
    return app.exec();
}
