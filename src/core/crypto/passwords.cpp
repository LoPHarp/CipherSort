// LoPHarp · CipherSort
#include "crypto/passwords.h"
#include "crypto/wordlist.h"

#include <QHash>
#include <QStringList>
#include <algorithm>
#include <cmath>
#include <sodium.h>
#include <vector>

namespace cs {
namespace {

const QStringList &words()
{
    static const QStringList list = QString::fromLatin1(kWordList).split(' ');
    return list;
}

// Passwords people really pick; the rank stands for how early they are tried.
const QHash<QString, int> &commonPasswords()
{
    static const QHash<QString, int> table = [] {
        const QStringList list = QStringLiteral(
            "password qwerty admin welcome letmein monkey dragon master login iloveyou sunshine princess football "
            "shadow superman michael ninja mustang access flower hello freedom whatever trustno1 starwars passw0rd "
            "secret test user root guest love summer winter batman computer internet pokemon samsung google "
            "пароль любовь привет солнце наташа андрей сергей максим марина мама папа дмитрий денис россия украина "
            "спартак динамо зенит кошка собака счастье жизнь ночь хакер админ parol privet lubov natasha andrey denis")
            .split(' ');
        QHash<QString, int> t;
        for (int i = 0; i < list.size(); ++i)
            t.insert(list[i], i + 4);
        for (const QString &w : words())
            if (!t.contains(w))
                t.insert(w, 2048);
        return t;
    }();
    return table;
}

double charBits(QChar c)
{
    const ushort u = c.unicode();
    if (c.isDigit())
        return std::log2(10.0);
    if (QStringLiteral("-_. ").contains(c))
        return 2.5; // the first separators anyone tries
    if (u < 0x80)
        return c.isLetter() ? std::log2(26.0) + 0.6 : std::log2(33.0);
    return std::log2(66.0);
}

bool isKeyboardRun(const QString &s)
{
    static const QStringList rows = {"`1234567890-=", "qwertyuiop[]", "asdfghjkl;'", "zxcvbnm,./", "1qaz2wsx3edc4rfv",
                                     QStringLiteral("йцукенгшщзхъ"), QStringLiteral("фывапролджэ"), QStringLiteral("ячсмитьбю")};
    for (const QString &row : rows) {
        if (row.contains(s))
            return true;
        QString back = row;
        std::reverse(back.begin(), back.end());
        if (back.contains(s))
            return true;
    }
    return false;
}

// +1 for abc/123, -1 for cba/321, 0 for aaa, 2 for anything else
int runStep(const QString &s, int from, int to)
{
    const int step = s[from + 1].unicode() - s[from].unicode();
    if (step < -1 || step > 1)
        return 2;
    for (int i = from + 1; i + 1 < to; ++i)
        if (s[i + 1].unicode() - s[i].unicode() != step)
            return 2;
    return step;
}

}

QString generatePassword(const PasswordOptions &o)
{
    initCrypto();
    QStringList sets;
    if (o.lower)
        sets << "abcdefghijklmnopqrstuvwxyz";
    if (o.upper)
        sets << "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    if (o.digits)
        sets << "0123456789";
    if (o.symbols)
        sets << "!@#$%^&*()-_=+[]{};:,.?/|";
    if (sets.isEmpty() || o.length < sets.size())
        return {};
    if (o.skipLookalikes)
        for (QString &s : sets)
            s.removeIf([](QChar c) { return QStringLiteral("Il1|O0o").contains(c); });

    const auto pick = [](const QString &from) { return from[int(randombytes_uniform(quint32(from.size())))]; };
    const QString all = sets.join(QString());
    QString result;
    for (const QString &s : sets)
        result += pick(s);
    while (result.size() < o.length)
        result += pick(all);
    for (int i = int(result.size()) - 1; i > 0; --i) {
        const int j = int(randombytes_uniform(quint32(i) + 1));
        const QChar t = result[i];
        result[i] = result[j];
        result[j] = t;
    }
    return result;
}

QString generatePhrase(int count, QChar separator)
{
    initCrypto();
    QStringList result;
    for (int i = 0; i < count; ++i)
        result << words()[int(randombytes_uniform(quint32(words().size())))];
    return result.join(separator);
}

double passwordBits(const QString &password)
{
    const int n = int(password.size());
    if (n == 0)
        return 0;
    const QString lower = password.toLower();
    const auto &known = commonPasswords();

    // cheapest way to spell the password out of guessable pieces
    std::vector<double> best(std::size_t(n) + 1, 1e9);
    best[0] = 0;
    for (int i = 0; i < n; ++i) {
        const double base = best[std::size_t(i)];
        const auto offer = [&](int end, double cost) {
            double &slot = best[std::size_t(end)];
            slot = std::min(slot, base + cost);
        };
        offer(i + 1, charBits(password[i]));
        for (int end = i + 3; end <= std::min(n, i + 64); ++end) {
            const int len = end - i;
            const QString piece = lower.mid(i, len);
            const int step = runStep(lower, i, end);
            if (step == 0)
                offer(end, charBits(password[i]) + std::log2(double(len)));
            else if (step != 2)
                offer(end, 5 + std::log2(double(len)));
            if (len <= 16 && isKeyboardRun(piece))
                offer(end, 5 + std::log2(double(len)));
            if (len <= 12) {
                if (const auto it = known.constFind(piece); it != known.cend())
                    offer(end, std::log2(double(*it)) + (piece == password.mid(i, len) ? 0.5 : 2));
            }
            if (len == 4 && (piece.startsWith("19") || piece.startsWith("20")) && piece[2].isDigit() && piece[3].isDigit())
                offer(end, 6.5);
        }
    }
    return best[std::size_t(n)];
}

double crackSeconds(double bits, const KdfParams &params)
{
    // Argon2id is limited by memory speed. A card that moves 1 TB/s spends about
    // 0.5 GB per guess at 64 MiB and 3 passes, so 2000 guesses a second at best.
    const double unit = 64.0 * 1024 * 3;
    const double perSecond = 100 * 2000.0 * unit / (double(params.memoryKiB) * params.passes);
    return std::exp2(bits - 1) / perSecond;
}

}
