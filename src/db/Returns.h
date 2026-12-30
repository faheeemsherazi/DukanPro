#pragma once
#include <QString>

namespace Returns {
// Only a fully settled cash sale with no customer ledger is eligible.
bool record(qint64 saleId, const QString &reason);
}
