// LoPHarp · CipherSort
#pragma once
#include <QString>
#include <optional>

namespace cs {

// "1 250,50 грн" gives 1250.5, "file-7" gives 7
std::optional<double> firstNumber(const QString &line);

// 24.12.2026, 2026-12-24, 24/12/26, with or without a time: seconds since 1970
std::optional<qint64> firstDate(const QString &line);

}
