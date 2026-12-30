#pragma once
#include <QStringList>
#include <QPasswordDigestor>
#include <QRandomGenerator>
#include <QString>

namespace Passwords {
inline QString derive(const QString &password, const QByteArray &salt) {
    auto digest = QPasswordDigestor::deriveKeyPbkdf2(QCryptographicHash::Sha256,
        password.toUtf8(), salt, 600000, 32);
    return "pbkdf2-sha256$600000$" + QString::fromLatin1(salt.toHex()) +
           "$" + QString::fromLatin1(digest.toHex());
}
inline QString encode(const QString &password) {
    QByteArray salt(16, Qt::Uninitialized);
    for (auto &byte : salt) byte = char(QRandomGenerator::system()->generate() & 255);
    return derive(password,salt);
}
inline bool matches(const QString &password, const QString &encoded) {
    if (encoded.size()==64)
        return encoded==QString::fromLatin1(QCryptographicHash::hash(password.toUtf8(),QCryptographicHash::Sha256).toHex());
    auto fields = encoded.split('$');
    return fields.size()==4 && fields[2].size()==32 &&
           derive(password,QByteArray::fromHex(fields[2].toLatin1()))==encoded;
}
}
