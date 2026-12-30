#pragma once
#include <QString>

namespace Backup {
QString folder();
void setFolder(const QString &path);
void run(bool manual = false);
void startTimer();
}
