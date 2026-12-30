#include "Backup.h"
#include <QApplication>
#include <QDateTime>
#include <QDir>
#include <QMessageBox>
#include <QSaveFile>
#include <QSettings>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QThread>
#include <QTimer>
#include <QUuid>

namespace Backup {
QString folder() {
    return QSettings(QSettings::IniFormat, QSettings::UserScope, "DukanPro", "Recovery").value("folder").toString();
}

void setFolder(const QString &path) {
    QSettings(QSettings::IniFormat, QSettings::UserScope, "DukanPro", "Recovery").setValue("folder", path);
}

static bool snapshot(const QString &source, const QString &destination) {
    QTemporaryDir staging;
    if (!staging.isValid()) return false;
    const auto file = staging.filePath("snapshot.db");
    const auto name = QUuid::createUuid().toString();
    const bool ok = [&] {
        auto db = QSqlDatabase::addDatabase("QSQLITE", name);
        db.setDatabaseName(source);
        db.setConnectOptions("QSQLITE_OPEN_READONLY;QSQLITE_BUSY_TIMEOUT=5000");
        if (!db.open()) return false;
        QSqlQuery query(db);
        if (!query.prepare("VACUUM INTO ?")) return false;
        query.addBindValue(file);
        return query.exec();
    }();
    QSqlDatabase::removeDatabase(name);
    if (!ok) return false;

    QFile input(file);
    QSaveFile output(destination);
    if (!input.open(QIODevice::ReadOnly) || !output.open(QIODevice::WriteOnly)) return false;
    if (!output.setPermissions(QFile::ReadOwner | QFile::WriteOwner)) return false;
    QByteArray buffer(1024*256, Qt::Uninitialized);
    qint64 count;
    while ((count = input.read(buffer.data(), buffer.size())) > 0)
        if (output.write(buffer.data(), count) != count) return false;
    return count == 0 && output.commit();
}

void run(bool manual) {
    static bool busy = false;
    if (busy || folder().isEmpty()) {
        if (manual) QMessageBox::information(nullptr, "Backup",
            busy ? "Backup in progress." : "Choose a backup folder first.");
        return;
    }
    busy = true;
    const auto source = QSqlDatabase::database().databaseName();
    const auto target = QDir(folder()).filePath("DukanPro-" +
        QDateTime::currentDateTimeUtc().toString("yyyyMMdd-HHmmss-zzz") + ".db");
    auto worker = QThread::create([=] {
        const bool ok = snapshot(source, target);
        QMetaObject::invokeMethod(qApp, [=] {
            busy = false;
            if (!ok) QMessageBox::warning(nullptr, "Backup failed",
                "Check free space and folder access. Local sales are unaffected.\n" + target);
            else if (manual) QMessageBox::information(nullptr, "Backup saved",
                "Snapshot saved locally. Check your sync client for upload status.\n" + target);
        });
    });
    QObject::connect(worker, &QThread::finished, worker, &QObject::deleteLater);
    QObject::connect(qApp, &QCoreApplication::aboutToQuit, worker, [worker]{ worker->wait(); });
    worker->start();
}

void startTimer() {
    auto timer = new QTimer(qApp);
    QObject::connect(timer, &QTimer::timeout, [] { run(); });
    timer->start(3600000);
}
}
