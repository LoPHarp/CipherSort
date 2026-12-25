// LoPHarp · CipherSort
// CipherSort for the terminal and scripts: encrypt, decrypt, info, sort
#include "crypto/files.h"
#include "sort/sorter.h"
#include "text/textfile.h"

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QSaveFile>
#include <QTextStream>
#include <cstdio>

#ifdef Q_OS_WIN
#include <fcntl.h>
#include <io.h>
#include <windows.h>
#else
#include <termios.h>
#include <unistd.h>
#endif

namespace {

enum Exit { Ok = 0, Failed = 1, Misused = 2 };

void complain(const QString &text)
{
    QTextStream(stderr) << "ciphersort-cli: " << text << '\n';
}

QString words(cs::CryptoError e)
{
    using E = cs::CryptoError;
    switch (e) {
    case E::None: return "done";
    case E::EmptyPassword: return "the password is empty";
    case E::WrongPassword: return "wrong password";
    case E::NeedsKeyFile: return "a key file is needed, see --key-file";
    case E::NotEncrypted: return "not a CipherSort 3 file";
    case E::NewerVersion: return "made by a newer CipherSort";
    case E::UnsafeParameters: return "asks for too much memory, refused";
    case E::Damaged: return "damaged or altered";
    case E::Truncated: return "ends too early";
    case E::OutOfMemory: return "not enough memory";
    case E::ReadFailed: return "cannot be read";
    case E::WriteFailed: return "the result cannot be written";
    case E::Cancelled: return "stopped";
    }
    return {};
}

// The password is never an argument: arguments are visible to every program
// on the computer and stay in the history of the shell.
QString askPassword(const char *question)
{
    fputs(question, stderr);
    fflush(stderr);
#ifdef Q_OS_WIN
    const HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode = 0;
    const bool console = GetConsoleMode(in, &mode);
    QString answer;
    if (console) {
        SetConsoleMode(in, mode & ~DWORD(ENABLE_ECHO_INPUT));
        wchar_t buffer[1024];
        DWORD read = 0;
        if (ReadConsoleW(in, buffer, 1024, &read, nullptr))
            answer = QString::fromWCharArray(buffer, int(read));
        SetConsoleMode(in, mode);
        SecureZeroMemory(buffer, sizeof buffer);
    } else {
        answer = QTextStream(stdin).readLine();
    }
#else
    termios was {};
    const bool console = isatty(STDIN_FILENO) && tcgetattr(STDIN_FILENO, &was) == 0;
    if (console) {
        termios quiet = was;
        quiet.c_lflag &= ~tcflag_t(ECHO);
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &quiet);
    }
    static QTextStream in(stdin);
    QString answer = in.readLine();
    if (console)
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &was);
#endif
    if (console)
        fputs("\n", stderr);
    while (answer.endsWith('\n') || answer.endsWith('\r'))
        answer.chop(1);
    return answer;
}

bool takePassword(const QString &file, bool twice, QString *password)
{
    if (!file.isEmpty()) {
        QFile f(file);
        if (!f.open(QIODevice::ReadOnly)) {
            complain("cannot read " + file);
            return false;
        }
        *password = QString::fromUtf8(f.readLine()).remove('\n').remove('\r');
        return true;
    }
    *password = askPassword("Password: ");
    if (twice && askPassword("Again: ") != *password) {
        complain("the passwords differ");
        return false;
    }
    return true;
}

bool takeKeyFile(const QString &path, QByteArray *digest)
{
    if (path.isEmpty())
        return true;
    QFile f(path);
    if (f.open(QIODevice::ReadOnly) && cs::keyFileDigest(f, digest) == cs::CryptoError::None)
        return true;
    complain("cannot read the key file " + path);
    return false;
}

template<typename T>
bool choose(const QCommandLineParser &p, const QString &option, const QList<QPair<QString, T>> &names, T *value)
{
    if (!p.isSet(option))
        return true;
    QStringList all;
    for (const auto &[name, v] : names) {
        if (p.value(option) == name) {
            *value = v;
            return true;
        }
        all << name;
    }
    complain("--" + option + " is one of: " + all.join(", "));
    return false;
}

int info(const QStringList &files)
{
    int status = Ok;
    QTextStream out(stdout);
    for (const QString &path : files) {
        QFile f(path);
        cs::ContainerHeader h;
        QByteArray head;
        if (f.open(QIODevice::ReadOnly)) {
            head = f.peek(4096);
            if (cs::looksArmored(head))
                head = cs::fromArmor(f.readAll());
        }
        const cs::CryptoError e = !f.isOpen() ? cs::CryptoError::ReadFailed
            : !cs::looksEncrypted(head)       ? cs::CryptoError::NotEncrypted
                                              : cs::readHeader(head.left(cs::ContainerHeader::Size), &h);
        if (e != cs::CryptoError::None) {
            complain(path + ": " + words(e));
            status = Failed;
            continue;
        }
        out << path << ": XChaCha20-Poly1305, Argon2id " << h.params.passes << " passes, " << h.params.memoryKiB / 1024 << " MiB"
            << (h.usesKeyFile ? ", key file" : "") << '\n';
    }
    return status;
}

int crypt(const QCommandLineParser &p, bool encrypting, const QStringList &files)
{
    cs::KdfParams params = cs::KdfParams::strong();
    if (!choose<cs::KdfParams>(p, "level", {{"fast", cs::KdfParams::fast()}, {"strong", cs::KdfParams::strong()}, {"maximum", cs::KdfParams::maximum()}}, &params))
        return Misused;
    QString password;
    QByteArray digest;
    if (!takeKeyFile(p.value("key-file"), &digest) || !takePassword(p.value("password-file"), encrypting, &password))
        return Misused;
    cs::FileKey key;
    if (encrypting) {
        const cs::CryptoError e = cs::FileKey::create(password, digest, params, &key);
        if (e != cs::CryptoError::None) {
            complain(words(e));
            return Failed;
        }
    }
    int status = Ok;
    for (const QString &path : files) {
        const cs::FileOutcome r = encrypting ? cs::encryptFile(path, key, p.isSet("remove")) : cs::decryptFile(path, password, digest, &key, p.isSet("remove"));
        if (r.error != cs::CryptoError::None) {
            complain(path + ": " + words(r.error));
            status = Failed;
            continue;
        }
        QTextStream(stdout) << r.target << '\n';
    }
    return status;
}

int sort(const QCommandLineParser &p, const QStringList &files)
{
    cs::SortOptions o;
    using G = cs::GroupBy;
    using O = cs::OrderBy;
    using D = cs::Duplicates;
    using S = cs::SameWhen;
    using W = cs::GroupOrder;
    if (!choose<G>(p, "group", {{"none", G::None}, {"prefix", G::Prefix}, {"letter", G::FirstLetter}, {"site", G::Site}, {"column", G::Column}, {"length", G::Length}, {"same", G::Same}}, &o.groupBy)
        || !choose<O>(p, "order", {{"alphabet", O::Alphabet}, {"original", O::Original}, {"number", O::Number}, {"date", O::Date}, {"length", O::Length}}, &o.orderBy)
        || !choose<W>(p, "groups-by", {{"name", W::ByName}, {"size", W::BySize}, {"met", W::AsMet}}, &o.groupOrder)
        || !choose<D>(p, "duplicates", {{"keep", D::Keep}, {"remove", D::Remove}, {"end", D::MoveToEnd}}, &o.duplicates)
        || !choose<S>(p, "same", {{"exact", S::Exact}, {"case", S::IgnoreCase}, {"link", S::SameLink}}, &o.sameWhen))
        return Misused;
    o.descending = p.isSet("descending");
    o.headers = p.isSet("headers");
    o.matchCase = p.isSet("match-case");
    if (p.isSet("prefix-length"))
        o.prefixLength = std::max(1, p.value("prefix-length").toInt());
    if (p.isSet("column"))
        o.column = std::max(1, p.value("column").toInt());
    if (p.isSet("separator"))
        o.separator = p.value("separator").replace("\\t", "\t");
    if (p.isSet("in-place") && (files.isEmpty() || files.contains("-"))) {
        complain("--in-place needs a file");
        return Misused;
    }

    for (const QString &path : files.isEmpty() ? QStringList{"-"} : files) {
        QFile in(path);
        const bool opened = path == "-" ? in.open(stdin, QIODevice::ReadOnly) : in.open(QIODevice::ReadOnly);
        if (!opened) {
            complain(path + ": cannot be read");
            return Failed;
        }
        const QByteArray bytes = in.readAll();
        in.close();
        if (cs::looksEncrypted(bytes) || cs::looksArmored(bytes) || cs::looksBinary(bytes)) {
            complain(path + ": not a text");
            return Failed;
        }
        const cs::TextData text = cs::decodeText(bytes);
        const QByteArray sorted = cs::encodeText(cs::sortLines(text.lines, o).lines, text.format);
        if (p.isSet("in-place")) {
            QSaveFile out(path);
            if (!out.open(QIODevice::WriteOnly) || out.write(sorted) != sorted.size() || !out.commit()) {
                complain(path + ": the result cannot be written");
                return Failed;
            }
        } else {
            QFile out;
            if (!out.open(stdout, QIODevice::WriteOnly) || out.write(sorted) != sorted.size())
                return Failed;
        }
    }
    return Ok;
}

}

int main(int argc, char *argv[])
{
#ifdef Q_OS_WIN
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName("ciphersort-cli");
    QCoreApplication::setApplicationVersion(CIPHERSORT_VERSION);
    if (!cs::initCrypto()) {
        complain("libsodium did not start");
        return Failed;
    }

    QCommandLineParser p;
    p.setApplicationDescription("Encrypts any files and sorts text lists.\n\n"
                                "  ciphersort-cli encrypt photo.jpg notes.txt\n"
                                "  ciphersort-cli decrypt photo.jpg.csort\n"
                                "  ciphersort-cli info photo.jpg.csort\n"
                                "  ciphersort-cli sort links.txt --group site --duplicates remove --same link --headers");
    p.addHelpOption();
    p.addVersionOption();
    p.addPositionalArgument("command", "encrypt, decrypt, info or sort");
    p.addPositionalArgument("files", "Files; for sort also \"-\", the standard input", "[files...]");
    p.addOptions({
        {"key-file", "Second secret: any file.", "file"},
        {"password-file", "Read the password from the first line of a file instead of asking.", "file"},
        {"level", "Cost of one password guess: fast (64 MiB), strong (256 MiB), maximum (1 GiB).", "level"},
        {"remove", "Delete the source once the result was checked."},
        {"group", "sort: none, prefix, letter, site, column, length, same.", "by"},
        {"groups-by", "sort: name, size, met.", "order"},
        {"prefix-length", "sort: characters of the prefix, 5 by default.", "n"},
        {"separator", "sort: between columns, \";\" by default.", "text"},
        {"column", "sort: number of the column, from 1.", "n"},
        {"headers", "sort: a title above each group."},
        {"order", "sort: alphabet, original, number, date, length.", "by"},
        {"descending", "sort: largest first."},
        {"duplicates", "sort: keep, remove, end.", "what"},
        {"same", "sort: exact, case (ignore it), link (the same page).", "when"},
        {"match-case", "sort: tell capital letters apart."},
        {"in-place", "sort: write the result into the same file."},
    });
    p.process(app);

    QStringList files = p.positionalArguments();
    const QString command = files.isEmpty() ? QString() : files.takeFirst();
    if (command == "sort")
        return sort(p, files);
    if (files.isEmpty() || (command != "encrypt" && command != "decrypt" && command != "info")) {
        fputs(qPrintable(p.helpText()), stderr);
        return Misused;
    }
    if (command == "info")
        return info(files);
    return crypt(p, command == "encrypt", files);
}
