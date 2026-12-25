// LoPHarp · CipherSort
#include "samples.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStringList>

// Nothing here is real
namespace {
void put(const QString &path, const QString &text)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    if (f.open(QIODevice::WriteOnly))
        f.write(text.toUtf8());
}
}

Samples::Samples(const QString &language)
{
    if (language == "ru") {
        folder = "Списки", bookmarks = "Закладки.txt", week = "План на неделю.txt", spending = "Расходы.csv", games = "Игры.txt";
        codes = "Коды", backup = "Запасные коды.txt", guest = "Wi-Fi гостевой.txt";
        m_week = "Понедельник: собрать стенд, проверить датчики\nВторник: созвон с Мариной в 11:30\nСреда: сдать макет сайта\nЧетверг: купить блок питания 12 В\n"
                 "Пятница: резервная копия\nСуббота: велосипед, если без дождя\nВоскресенье: ничего не планировать\n";
        m_spending = "2026-12-03;продукты;1 240,50\n2026-12-01;связь;300\n2026-12-14;железо;4 890\n2026-12-09;продукты;980,20\n2026-12-20;подарки;2 500\n"
                     "2026-12-11;транспорт;410\n2026-12-17;продукты;1 105,70\n2026-12-05;железо;760\n";
        m_codes = "Почта  8391-2210\nПочта  1120-7754\nФорум  6605-9918\nИгры   4417-3302\nИгры   9086-5521\nОблако 7743-1096\n";
        m_guest = "Сеть: Гостевая\nПароль: made-up-example\n";
    } else if (language == "uk") {
        folder = "Списки", bookmarks = "Закладки.txt", week = "План на тиждень.txt", spending = "Витрати.csv", games = "Ігри.txt";
        codes = "Коди", backup = "Запасні коди.txt", guest = "Wi-Fi гостьовий.txt";
        m_week = "Понеділок: зібрати стенд, перевірити датчики\nВівторок: дзвінок з Мариною об 11:30\nСереда: здати макет сайту\nЧетвер: купити блок живлення 12 В\n"
                 "П'ятниця: резервна копія\nСубота: велосипед, якщо без дощу\nНеділя: нічого не планувати\n";
        m_spending = "2026-12-03;продукти;1 240,50\n2026-12-01;зв'язок;300\n2026-12-14;залізо;4 890\n2026-12-09;продукти;980,20\n2026-12-20;подарунки;2 500\n"
                     "2026-12-11;транспорт;410\n2026-12-17;продукти;1 105,70\n2026-12-05;залізо;760\n";
        m_codes = "Пошта  8391-2210\nПошта  1120-7754\nФорум  6605-9918\nІгри   4417-3302\nІгри   9086-5521\nХмара  7743-1096\n";
        m_guest = "Мережа: Гостьова\nПароль: made-up-example\n";
    } else if (language == "el") {
        folder = "Λίστες", bookmarks = "Σελιδοδείκτες.txt", week = "Πλάνο εβδομάδας.txt", spending = "Έξοδα.csv", games = "Παιχνίδια.txt";
        codes = "Κωδικοί", backup = "Εφεδρικοί κωδικοί.txt", guest = "Wi-Fi επισκεπτών.txt";
        m_week = "Δευτέρα: συναρμολόγηση, έλεγχος αισθητήρων\nΤρίτη: κλήση με τη Μαρίνα στις 11:30\nΤετάρτη: παράδοση σχεδίου ιστότοπου\nΠέμπτη: αγορά τροφοδοτικού 12 V\n"
                 "Παρασκευή: αντίγραφο ασφαλείας\nΣάββατο: ποδήλατο, αν δεν βρέχει\nΚυριακή: κανένα σχέδιο\n";
        m_spending = "2026-12-03;τρόφιμα;1 240,50\n2026-12-01;τηλέφωνο;300\n2026-12-14;υλικά;4 890\n2026-12-09;τρόφιμα;980,20\n2026-12-20;δώρα;2 500\n"
                     "2026-12-11;μεταφορές;410\n2026-12-17;τρόφιμα;1 105,70\n2026-12-05;υλικά;760\n";
        m_codes = "Email      8391-2210\nEmail      1120-7754\nΦόρουμ     6605-9918\nΠαιχνίδια  4417-3302\nΠαιχνίδια  9086-5521\nCloud      7743-1096\n";
        m_guest = "Δίκτυο: Επισκέπτες\nΚωδικός: made-up-example\n";
    } else {
        folder = "Lists", bookmarks = "Bookmarks.txt", week = "Week plan.txt", spending = "Spending.csv", games = "Games.txt";
        codes = "Codes", backup = "Backup codes.txt", guest = "Guest Wi-Fi.txt";
        m_week = "Monday: build the test bench, check the sensors\nTuesday: call with Marina at 11:30\nWednesday: hand over the site layout\nThursday: buy a 12 V power supply\n"
                 "Friday: backup\nSaturday: cycling, unless it rains\nSunday: plan nothing\n";
        m_spending = "2026-12-03;groceries;1 240.50\n2026-12-01;phone;300\n2026-12-14;hardware;4 890\n2026-12-09;groceries;980.20\n2026-12-20;gifts;2 500\n"
                     "2026-12-11;transport;410\n2026-12-17;groceries;1 105.70\n2026-12-05;hardware;760\n";
        m_codes = "Mail   8391-2210\nMail   1120-7754\nForum  6605-9918\nGames  4417-3302\nGames  9086-5521\nCloud  7743-1096\n";
        m_guest = "Network: Guest\nPassword: made-up-example\n";
    }
}

void Samples::write(const QString &root) const
{
    const QStringList links = {
        "https://github.com/qt/qtbase", "https://www.youtube.com/watch?v=dQw4w9WgXcQ", "https://habr.com/ru/articles/780000/",
        "https://en.wikipedia.org/wiki/Argon2", "https://store.steampowered.com/app/620/Portal_2/", "https://github.com/jedisct1/libsodium",
        "https://doc.qt.io/qt-6/qtquick-index.html", "https://github.com/qt/qtbase?utm_source=chat", "https://stackoverflow.com/questions/11227809",
        "https://www.youtube.com/watch?v=9bZkp7q19f0", "https://habr.com/ru/articles/790000/", "https://en.wikipedia.org/wiki/ChaCha20-Poly1305",
        "https://store.steampowered.com/app/570/Dota_2/", "https://www.youtube.com/watch?v=dQw4w9WgXcQ", "https://doc.qt.io/qt-6/qabstractlistmodel.html",
        "https://github.com/ninja-build/ninja", "https://habr.com/ru/articles/780000/#comments", "https://stackoverflow.com/questions/231767",
        "https://en.wikipedia.org/wiki/Entropy_(information_theory)", "https://github.com/JetBrains/JetBrainsMono", "https://store.steampowered.com/app/620/Portal_2/",
        "https://doc.qt.io/qt-6/qtqml-index.html", "https://github.com/jedisct1/libsodium/", "https://www.youtube.com/watch?v=kJQP7kiw5Fk",
        "https://cmake.org/cmake/help/latest/", "https://habr.com/ru/articles/800000/", "https://stackoverflow.com/questions/11227809",
        "https://en.wikipedia.org/wiki/Argon2", "https://github.com/microsoft/vscode-codicons", "https://cmake.org/cmake/help/latest/manual/cmake-qt.7.html",
        "https://store.steampowered.com/app/400/Portal/", "https://github.com/KDE/kwin", "https://doc.qt.io/qt-6/qtquick-index.html",
        "https://habr.com/ru/articles/790000/", "https://www.youtube.com/watch?v=9bZkp7q19f0&feature=share", "https://github.com/qt/qtdeclarative",
        "https://en.wikipedia.org/wiki/Merge_sort", "https://stackoverflow.com/questions/3437059", "https://github.com/KDE/plasma-desktop"};
    put(root + '/' + bookmarks, links.join('\n') + '\n');
    put(root + '/' + week, m_week);
    put(root + '/' + spending, m_spending);
    put(root + '/' + games, "Portal 2\nHades\nStardew Valley\nCeleste\nHollow Knight\nportal 2\nFactorio\nOuter Wilds\nHades\nDisco Elysium\n");
    put(root + '/' + codes + '/' + backup, m_codes);
    put(root + '/' + codes + '/' + guest, m_guest);
}
