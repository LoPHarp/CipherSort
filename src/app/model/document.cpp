// LoPHarp · CipherSort
#include "model/document.h"
#include "crypto/legacy.h"
#include "crypto/linecipher.h"

#include <QBuffer>
#include <QFile>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QSaveFile>
#include <QtConcurrent>

namespace {

cs::KdfParams paramsOf(int level)
{
    return level <= 0 ? cs::KdfParams::fast() : level == 1 ? cs::KdfParams::strong() : cs::KdfParams::maximum();
}

Document::Problem readKeyFile(const QString &path, QByteArray *digest)
{
    digest->clear();
    if (path.isEmpty())
        return Document::NoProblem;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || cs::keyFileDigest(file, digest) != cs::CryptoError::None)
        return Document::KeyFileUnreadable;
    return Document::NoProblem;
}

bool writeWhole(const QString &path, const QByteArray &bytes)
{
    // Written next to the old file and renamed over it, so a power cut leaves
    // either the old version or the new one.
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit();
}

bool eraseFile(const QString &path)
{
    QFile file(path);
    if (file.open(QIODevice::ReadWrite)) {
        const QByteArray zeros(1 << 16, '\0');
        for (qint64 left = file.size(); left > 0;) {
            const qint64 n = file.write(zeros.constData(), std::min<qint64>(left, zeros.size()));
            if (n <= 0)
                break;
            left -= n;
        }
        file.close();
    }
    return QFile::remove(path);
}

}

struct Document::JobResult
{
    Problem problem = NoProblem;
    QByteArray bytes;
    QStringList lines;
    std::shared_ptr<cs::FileKey> key;
    cs::Metadata meta;
    bool flag = false;
    int number = 0;
};

Document::Document(QObject *parent)
    : QObject(parent)
    , m_model(this)
{
    m_history.reset(History::Kind::Opened, 0);
}

Document::~Document()
{
    cancel();
    if (m_state == Unlocked)
        wipeText();
}

// Best effort: Qt may have left copies of single strings elsewhere.
void Document::wipeText()
{
    m_history.clear();
    m_model.showLines({});
    for (QString &line : m_lines)
        if (line.isDetached())
            cs::wipe(line);
    m_lines.clear();
}

template<typename Work, typename Done>
void Document::run(Work work, Done done)
{
    setBusy(true);
    auto *watcher = new QFutureWatcher<std::shared_ptr<JobResult>>(this);
    connect(watcher, &QFutureWatcherBase::finished, this, [this, watcher, done] {
        const std::shared_ptr<JobResult> result = watcher->result();
        watcher->deleteLater();
        setBusy(false);
        if (result->problem != NoProblem)
            emit failed(result->problem);
        done(*result);
    });
    watcher->setFuture(QtConcurrent::run([work] { return std::make_shared<JobResult>(work()); }));
}

void Document::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void Document::setState(State state)
{
    m_state = state;
    emit stateChanged();
    emit historyChanged();
}

QString Document::title() const
{
    return m_path.isEmpty() ? QString() : QFileInfo(m_path).fileName();
}

Document::Problem Document::problemOf(cs::CryptoError e)
{
    using E = cs::CryptoError;
    switch (e) {
    case E::None: return NoProblem;
    case E::EmptyPassword: return EmptyPassword;
    case E::WrongPassword: return WrongPassword;
    case E::NeedsKeyFile: return NeedsKeyFile;
    case E::NotEncrypted: return Damaged;
    case E::NewerVersion: return NewerVersion;
    case E::UnsafeParameters: return UnsafeParameters;
    case E::Damaged: return Damaged;
    case E::Truncated: return Truncated;
    case E::OutOfMemory: return OutOfMemory;
    case E::ReadFailed: return CannotRead;
    case E::WriteFailed: return CannotWrite;
    case E::Cancelled: return Cancelled;
    }
    return Damaged;
}

// -- file ---------------------------------------------------------------

void Document::rememberDisk()
{
    const QFileInfo info(m_path);
    m_diskTime = info.lastModified();
    m_diskSize = info.size();
}

bool Document::changedOutside() const
{
    const QFileInfo info(m_path);
    return info.exists() && (info.lastModified() != m_diskTime || info.size() != m_diskSize);
}

Document::Problem Document::load(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return CannotRead;
    const QByteArray bytes = file.readAll();
    if (file.error() != QFileDevice::NoError)
        return CannotRead;
    m_path = QFileInfo(path).absoluteFilePath();
    const Problem p = loadBytes(bytes);
    if (p != NoProblem)
        return p;
    rememberDisk();
    emit pathChanged();
    emit stateChanged();
    return NoProblem;
}

Document::Problem Document::loadBytes(const QByteArray &bytes)
{
    QByteArray box = bytes;
    if (cs::looksArmored(bytes.left(64 * 1024 * 1024)))
        box = cs::fromArmor(bytes);
    if (cs::looksEncrypted(box)) {
        const cs::CryptoError e = cs::readHeader(box.left(cs::ContainerHeader::Size), &m_header);
        if (e != cs::CryptoError::None)
            return problemOf(e);
        m_oldFormat = false;
        enterLocked(box);
        return NoProblem;
    }
    if (cs::maybeLegacy(bytes.left(4096), QFileInfo(m_path).fileName())) {
        m_header = {};
        m_oldFormat = true;
        enterLocked(bytes);
        return NoProblem;
    }
    if (cs::looksBinary(bytes))
        return IsBinary;
    const cs::TextData data = cs::decodeText(bytes);
    m_lines = data.lines;
    m_format = data.format;
    m_key.clear();
    m_history.reset(History::Kind::Opened, int(m_lines.size()));
    showAll();
    emit formatChanged();
    setState(Plain);
    return NoProblem;
}

void Document::newFile(const QStringList &lines)
{
    m_lines = lines.isEmpty() ? QStringList{QString()} : lines;
    m_format = {};
    m_history.reset(History::Kind::Opened, int(m_lines.size()));
    if (!lines.isEmpty())
        m_history.markUnsaved();
    showAll();
    setState(Plain);
}

cs::Metadata Document::metadata() const
{
    cs::Metadata meta;
    meta.name = QFileInfo(m_path).fileName();
    if (meta.name.endsWith(".csort", Qt::CaseInsensitive))
        meta.name.chop(6);
    meta.modifiedMs = QDateTime::currentMSecsSinceEpoch();
    meta.isText = true;
    meta.encoding = m_format.encoding;
    meta.lineEnd = cs::lineEndName(m_format.lineEnd);
    return meta;
}

QByteArray Document::bytes() const
{
    return cs::encodeText(m_lines, m_format);
}

void Document::save(bool force)
{
    if (m_busy || m_state == Locked)
        return;
    if (m_path.isEmpty()) {
        emit failed(NoPath);
        return;
    }
    if (!force && m_wasEncrypted) {
        emit failed(WouldExpose);
        return;
    }
    if (!force && changedOutside()) {
        emit failed(ChangedOutside);
        return;
    }
    bool lossy = false;
    const QByteArray plain = cs::encodeText(m_lines, m_format, &lossy);
    if (lossy && !force) {
        emit failed(LettersLost);
        return;
    }
    if (m_state == Plain) {
        if (!writeWhole(m_path, plain)) {
            emit failed(CannotWrite);
            return;
        }
        rememberDisk();
        m_wasEncrypted = false;
        m_history.markSaved();
        emit historyChanged();
        emit stateChanged();
        emit saved();
        return;
    }
    const auto key = std::make_shared<cs::FileKey>(m_key.copy());
    cs::Metadata meta = metadata();
    meta.size = plain.size();
    const int position = m_history.position();
    run([key, meta, plain, path = m_path] {
            JobResult r;
            QBuffer in, out;
            in.setData(plain);
            in.open(QIODevice::ReadOnly);
            out.open(QIODevice::WriteOnly);
            r.problem = problemOf(cs::seal(in, out, *key, meta));
            if (r.problem == NoProblem && !writeWhole(path, out.data()))
                r.problem = CannotWrite;
            return r;
        },
        [this, position](const JobResult &r) {
            if (r.problem != NoProblem)
                return;
            rememberDisk();
            if (m_history.position() == position)
                m_history.markSaved();
            emit historyChanged();
            emit saved();
        });
}

void Document::saveAs(const QString &path)
{
    if (m_busy || m_state == Locked || path.isEmpty())
        return;
    m_path = QFileInfo(path).absoluteFilePath();
    m_diskTime = {};
    emit pathChanged();
    save(true);
}

void Document::saveOpenCopy(const QString &path)
{
    if (m_state != Unlocked)
        return;
    if (writeWhole(path, bytes()))
        emit saved();
    else
        emit failed(CannotWrite);
}

void Document::reopenAs(const QString &encoding)
{
    if (m_state != Plain || m_path.isEmpty() || isModified())
        return;
    QFile file(m_path);
    if (!file.open(QIODevice::ReadOnly)) {
        emit failed(CannotRead);
        return;
    }
    const cs::TextData data = cs::decodeText(file.readAll(), encoding);
    m_lines = data.lines;
    m_format = data.format;
    m_history.reset(History::Kind::Opened, int(m_lines.size()));
    showAll();
    emit formatChanged();
    emit historyChanged();
}

void Document::setEncoding(const QString &encoding)
{
    if (m_format.encoding == encoding || !cs::encodings().contains(encoding))
        return;
    m_format.encoding = encoding;
    m_history.markUnsaved();
    emit formatChanged();
    emit historyChanged();
}

void Document::setLineEnd(const QString &name)
{
    if (lineEnd() == name)
        return;
    m_format.lineEnd = cs::lineEndFromName(name);
    m_history.markUnsaved();
    emit formatChanged();
    emit historyChanged();
}

// -- protection ---------------------------------------------------------

QString Document::protectedPath() const
{
    if (m_path.isEmpty() || m_path.endsWith(".csort", Qt::CaseInsensitive))
        return m_path;
    return m_path + ".csort";
}

void Document::protect(const QString &password, const QString &keyFile, int level, const QString &target, bool removeOriginal)
{
    if (m_busy || m_state == Locked)
        return;
    if (password.isEmpty()) {
        emit failed(EmptyPassword);
        return;
    }
    if (target.isEmpty()) {
        emit failed(NoPath);
        return;
    }
    bool lossy = false;
    const QByteArray plain = cs::encodeText(m_lines, m_format, &lossy);
    if (lossy)
        m_format.encoding = cs::encodings().first(); // inside the container nothing forces the old encoding
    const QByteArray body = lossy ? bytes() : plain;
    cs::Metadata meta = metadata();
    meta.size = body.size();
    const QString original = m_state == Plain && m_path != target ? m_path : QString();
    m_cancel = std::make_shared<std::atomic_bool>(false);
    const auto cancelled = m_cancel;

    run([=] {
            JobResult r;
            QByteArray digest;
            r.problem = readKeyFile(keyFile, &digest);
            if (r.problem != NoProblem)
                return r;
            r.key = std::make_shared<cs::FileKey>();
            r.problem = problemOf(cs::FileKey::create(password, digest, paramsOf(level), r.key.get()));
            if (r.problem != NoProblem)
                return r;
            if (*cancelled) {
                r.problem = Cancelled;
                return r;
            }
            QBuffer in, out;
            in.setData(body);
            in.open(QIODevice::ReadOnly);
            out.open(QIODevice::WriteOnly);
            r.problem = problemOf(cs::seal(in, out, *r.key, meta));
            if (r.problem != NoProblem)
                return r;
            if (!writeWhole(target, out.data())) {
                r.problem = CannotWrite;
                return r;
            }
            r.bytes = out.data();
            if (removeOriginal && !original.isEmpty()) {
                // read back what really reached the disk before anything is deleted
                QFile check(target);
                QBuffer back;
                back.open(QIODevice::WriteOnly);
                r.flag = check.open(QIODevice::ReadOnly) && cs::unseal(check, back, *r.key, nullptr) == cs::CryptoError::None
                    && back.data() == body && eraseFile(original);
            }
            return r;
        },
        [this, body, target, original, removeOriginal](const JobResult &r) {
            if (r.problem != NoProblem)
                return;
            m_path = target;
            m_header = {};
            cs::readHeader(r.bytes.left(cs::ContainerHeader::Size), &m_header);
            m_oldFormat = m_wasEncrypted = false;
            rememberDisk();
            emit pathChanged();
            emit cipherReady(body, r.bytes);
            enterLocked(r.bytes);
            emit locked();
            if (removeOriginal && r.flag)
                emit originalRemoved();
            else if (!original.isEmpty())
                emit originalKept(original);
        });
}

QString Document::unprotectedPath() const
{
    return m_path.endsWith(".csort", Qt::CaseInsensitive) && m_path.size() > 6 ? m_path.chopped(6) : m_path;
}

void Document::unprotect()
{
    if (m_busy || m_state != Unlocked)
        return;
    if (changedOutside()) {
        emit failed(ChangedOutside);
        return;
    }
    bool lossy = false;
    QByteArray plain = cs::encodeText(m_lines, m_format, &lossy);
    if (lossy) {
        m_format.encoding = cs::encodings().first();
        plain = bytes();
    }
    const QString encrypted = m_path, target = unprotectedPath();
    if (!writeWhole(target, plain)) {
        emit failed(CannotWrite);
        return;
    }
    // only after the open text is safely on the disk
    if (target != encrypted)
        QFile::remove(encrypted);
    m_path = target;
    m_header = {};
    m_key.clear();
    m_wasEncrypted = false;
    rememberDisk();
    m_history.markSaved();
    emit pathChanged();
    emit formatChanged();
    setState(Plain);
    emit decrypted();
}

void Document::enterLocked(const QByteArray &cipher)
{
    m_key.clear();
    wipeText();
    m_model.showBytes(cipher);
    setState(Locked);
    emit textChanged();
}

void Document::unlock(const QString &password, const QString &keyFile)
{
    if (m_busy || m_state != Locked)
        return;
    if (m_oldFormat) {
        openOldFormat(password);
        return;
    }
    m_cancel = std::make_shared<std::atomic_bool>(false);
    run([password, keyFile, path = m_path] {
            JobResult r;
            QByteArray digest;
            r.problem = readKeyFile(keyFile, &digest);
            if (r.problem != NoProblem)
                return r;
            QFile file(path);
            if (!file.open(QIODevice::ReadOnly)) {
                r.problem = CannotRead;
                return r;
            }
            QByteArray box = file.readAll();
            if (cs::looksArmored(box))
                box = cs::fromArmor(box);
            QBuffer in, out;
            in.setData(box);
            in.open(QIODevice::ReadOnly);
            out.open(QIODevice::WriteOnly);
            r.key = std::make_shared<cs::FileKey>();
            r.problem = problemOf(cs::unseal(in, out, password, digest, &r.meta, r.key.get()));
            if (r.problem == NoProblem) {
                r.bytes = out.data();
                if (!r.meta.isText && cs::looksBinary(r.bytes)) {
                    r.bytes.clear();
                    r.problem = NotText;
                }
            }
            return r;
        },
        [this](const JobResult &r) {
            if (r.problem != NoProblem)
                return;
            const cs::TextData data = r.meta.encoding.isEmpty() ? cs::decodeText(r.bytes) : cs::decodeText(r.bytes, r.meta.encoding);
            m_lines = data.lines;
            m_format = data.format;
            if (!r.meta.lineEnd.isEmpty())
                m_format.lineEnd = cs::lineEndFromName(r.meta.lineEnd);
            m_key = r.key->copy();
            rememberDisk();
            m_history.reset(History::Kind::Opened, int(m_lines.size()));
            showAll();
            emit formatChanged();
            setState(Unlocked);
            emit unlocked();
        });
}

void Document::openOldFormat(const QString &password)
{
    if (m_busy || m_path.isEmpty())
        return;
    QFile file(m_path);
    if (!file.open(QIODevice::ReadOnly)) {
        emit failed(CannotRead);
        return;
    }
    const cs::LegacyResult r = cs::openLegacy(file.readAll(), password);
    if (r.kind == cs::LegacyKind::None) {
        emit failed(m_oldFormat ? WrongPassword : NotOldFormat);
        return;
    }
    const cs::TextData data = cs::decodeText(r.plain);
    m_lines = data.lines;
    m_format = data.format;
    m_history.reset(History::Kind::Opened, int(m_lines.size()));
    // Becomes a new unsaved text: saving over the old file must be a decision
    m_history.markUnsaved();
    QString name = QFileInfo(m_path).fileName();
    if (name.startsWith("Crypted_"))
        name.remove(0, 8);
    m_path = QFileInfo(m_path).absolutePath() + '/' + name;
    m_oldFormat = false;
    m_wasEncrypted = true;
    rememberDisk();
    showAll();
    emit pathChanged();
    emit formatChanged();
    setState(Plain);
    emit oldFormatOpened(int(std::min<qsizetype>(cs::leakedPasswordBytes(r.kind), password.toUtf8().size())));
}

void Document::lock()
{
    if (m_busy || m_state != Unlocked)
        return;
    QFile file(m_path);
    if (!file.open(QIODevice::ReadOnly)) {
        emit failed(CannotRead);
        return;
    }
    QByteArray box = file.readAll();
    if (cs::looksArmored(box))
        box = cs::fromArmor(box);
    if (cs::readHeader(box.left(cs::ContainerHeader::Size), &m_header) != cs::CryptoError::None) {
        emit failed(Damaged);
        return;
    }
    const QByteArray before = bytes();
    emit cipherReady(before, box);
    enterLocked(box);
    emit locked();
}

void Document::cancel()
{
    if (m_cancel)
        *m_cancel = true;
}

void Document::hideSelected(const QString &password)
{
    const QList<int> chosen = m_model.selectedLines();
    if (m_busy || m_state == Locked || chosen.isEmpty())
        return;
    QStringList texts;
    for (const int i : chosen)
        texts << m_lines[i];
    run([texts, password] {
            JobResult r;
            r.problem = problemOf(cs::hideLines(texts, password, cs::KdfParams::fast(), &r.lines));
            return r;
        },
        [this, chosen](const JobResult &r) {
            if (r.problem != NoProblem)
                return;
            QStringList after = m_lines;
            for (int i = 0; i < chosen.size(); ++i)
                after[chosen[i]] = r.lines[i];
            pushWhole(History::Kind::Hidden, int(chosen.size()), after);
        });
}

void Document::revealHidden(const QString &password)
{
    if (m_busy || m_state == Locked)
        return;
    run([lines = m_lines, password] {
            JobResult r;
            r.problem = problemOf(cs::revealLines(lines, password, &r.lines));
            if (r.problem == Damaged && std::none_of(lines.begin(), lines.end(), [](const QString &l) { return cs::isHiddenLine(l); }))
                r.problem = NothingHidden;
            for (const QString &l : lines)
                r.number += cs::isHiddenLine(l);
            return r;
        },
        [this](const JobResult &r) {
            if (r.problem == NoProblem)
                pushWhole(History::Kind::Revealed, r.number, r.lines);
        });
}

// -- editing ------------------------------------------------------------

void Document::showAll(const QList<int> &origin, const QList<int> &groups)
{
    m_model.showLines(m_lines, origin, groups);
    emit textChanged();
}

void Document::push(History::Kind kind, int count, int at, const QStringList &before, const QStringList &after)
{
    History::Step s;
    s.kind = kind;
    s.count = count;
    s.at = at;
    s.before = before;
    s.after = after;
    m_history.push(std::move(s));
    m_lines = m_lines.mid(0, at) + after + m_lines.mid(at + before.size());
    m_model.spliceLines(m_lines, at, int(before.size()), int(after.size()));
    emit historyChanged();
    emit textChanged();
}

void Document::pushWhole(History::Kind kind, int count, const QStringList &after, const QList<int> &origin, const QList<int> &groups)
{
    if (after == m_lines)
        return;
    History::Step s;
    s.kind = kind;
    s.count = count;
    s.whole = true;
    s.before = m_lines;
    s.after = after;
    m_history.push(std::move(s));
    m_lines = after;
    showAll(origin, groups);
    emit historyChanged();
}

void Document::setLine(int line, const QString &text)
{
    if (m_state == Locked || line < 0 || line >= m_lines.size() || m_lines[line] == text)
        return;
    const QString before = m_lines[line];
    m_lines[line] = text;
    if (!m_history.extendTyping(line, text)) {
        History::Step s;
        s.kind = History::Kind::Typed;
        s.count = line + 1;
        s.at = line;
        s.before = {before};
        s.after = {text};
        m_history.push(std::move(s));
    }
    m_model.changeLine(line, text);
    emit historyChanged();
    emit textChanged();
}

void Document::splitLine(int line, int position)
{
    if (m_state == Locked || line < 0 || line >= m_lines.size())
        return;
    const QString text = m_lines[line];
    push(History::Kind::Inserted, 1, line, {text}, {text.left(position), text.mid(position)});
    emit editPlaced(line + 1, 0);
}

void Document::joinWithPrevious(int line)
{
    if (m_state == Locked || line <= 0 || line >= m_lines.size())
        return;
    const QString above = m_lines[line - 1], text = m_lines[line];
    push(History::Kind::Deleted, 1, line - 1, {above, text}, {above + text});
    emit editPlaced(line - 1, int(above.size()));
}

int Document::insertText(int line, const QString &text)
{
    if (m_state == Locked)
        return 0;
    QStringList added = cs::decodeText(text.toUtf8()).lines;
    if (added.isEmpty())
        return 0;
    const int at = std::clamp(line, 0, int(m_lines.size()));
    push(History::Kind::Inserted, int(added.size()), at, {}, added);
    QList<int> chosen;
    for (int i = 0; i < added.size(); ++i)
        chosen << at + i;
    m_model.selectLines(chosen);
    return int(added.size());
}

void Document::removeSelected()
{
    const QList<int> chosen = m_model.selectedLines();
    if (m_state == Locked || chosen.isEmpty())
        return;
    if (chosen.last() - chosen.first() + 1 == chosen.size()) {
        push(History::Kind::Deleted, int(chosen.size()), chosen.first(), m_lines.mid(chosen.first(), chosen.size()), {});
        return;
    }
    QStringList after;
    QList<int> origin;
    after.reserve(m_lines.size() - chosen.size());
    int next = 0;
    for (int i = 0; i < m_lines.size(); ++i) {
        if (next < chosen.size() && chosen[next] == i) {
            ++next;
            continue;
        }
        after << m_lines[i];
        origin << i;
    }
    pushWhole(History::Kind::Deleted, int(chosen.size()), after, origin);
}

void Document::moveSelected(int by)
{
    const QList<int> chosen = m_model.selectedLines();
    if (m_state == Locked || chosen.isEmpty() || by == 0)
        return;
    const int first = chosen.first(), count = int(chosen.size());
    if (chosen.last() - first + 1 != count)
        return; // only a solid block moves
    const int target = std::clamp(first + by, 0, int(m_lines.size()) - count);
    if (target == first)
        return;
    const int from = std::min(first, target), to = std::max(first, target) + count;
    const QStringList before = m_lines.mid(from, to - from);
    const QStringList block = m_lines.mid(first, count);
    QStringList rest = before;
    rest.remove(first - from, count);
    QStringList after = rest.mid(0, target - from) + block + rest.mid(target - from);
    push(History::Kind::Moved, count, from, before, after);
    QList<int> now;
    for (int i = 0; i < count; ++i)
        now << target + i;
    m_model.selectLines(now);
}

QString Document::selectedText() const
{
    QStringList texts;
    for (const int i : m_model.selectedLines())
        texts << m_lines[i];
    return texts.join('\n');
}

void Document::undo()
{
    goTo(m_history.position() - 1);
}

void Document::redo()
{
    goTo(m_history.position() + 1);
}

void Document::goTo(int step)
{
    if (m_state == Locked || step < 0 || step >= m_history.size() || step == m_history.position())
        return;
    while (m_history.position() > step)
        m_history.undo(&m_lines);
    while (m_history.position() < step)
        m_history.redo(&m_lines);
    showAll();
    emit historyChanged();
}

QVariantList Document::steps() const
{
    QVariantList list;
    if (m_state == Locked)
        return list;
    static const char *names[] = {"opened", "typed", "inserted", "deleted", "moved", "sorted", "edited", "replaced", "hidden", "revealed"};
    for (int i = 0; i < m_history.size(); ++i) {
        const History::Step &s = m_history.at(i);
        list << QVariantMap{{"kind", names[int(s.kind)]}, {"count", s.count}, {"time", s.when.toString("HH:mm:ss")}};
    }
    return list;
}

QStringList Document::linesOrSelected(bool onlySelected) const
{
    if (!onlySelected)
        return m_lines;
    QStringList result;
    for (const int i : m_model.selectedLines())
        result << m_lines[i];
    return result;
}

void Document::replaceSelection(History::Kind kind, const QStringList &with, const QList<int> &origin, const QList<int> &groups)
{
    const QList<int> chosen = m_model.selectedLines();
    if (chosen.isEmpty())
        return;
    // the result takes the place of the first chosen line
    QStringList after;
    QList<int> from, group;
    int next = 0;
    for (int i = 0; i <= m_lines.size(); ++i) {
        if (i == chosen.first()) {
            for (int k = 0; k < with.size(); ++k) {
                after << with[k];
                from << (origin[k] < 0 ? -1 : chosen[origin[k]]);
                group << (k < groups.size() ? groups[k] : -1);
            }
        }
        if (i == m_lines.size())
            break;
        if (next < chosen.size() && chosen[next] == i) {
            ++next;
            continue;
        }
        after << m_lines[i];
        from << i;
        group << -1;
    }
    const int at = chosen.first();
    pushWhole(kind, int(with.size()), after, from, group);
    QList<int> now;
    for (int k = 0; k < with.size(); ++k)
        now << at + k;
    m_model.selectLines(now);
}

void Document::applySort(const cs::SortResult &r, bool onlySelected)
{
    if (m_state == Locked)
        return;
    if (onlySelected)
        replaceSelection(History::Kind::Sorted, r.lines, r.origin, r.groupOf);
    else
        pushWhole(History::Kind::Sorted, int(r.lines.size()), r.lines, r.origin, r.groupOf);
}

void Document::applyEdit(const cs::EditResult &r, bool onlySelected)
{
    if (m_state == Locked)
        return;
    if (onlySelected)
        replaceSelection(History::Kind::Edited, r.lines, r.origin, {});
    else
        pushWhole(History::Kind::Edited, int(r.lines.size()), r.lines, r.origin);
}

int Document::applyReplace(const cs::SearchOptions &options, const QString &with)
{
    if (m_state == Locked)
        return 0;
    int count = 0;
    const QStringList after = cs::replaceAll(m_lines, options, with, &count);
    if (count)
        pushWhole(History::Kind::Replaced, count, after);
    return count;
}
