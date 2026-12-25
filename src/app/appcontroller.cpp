// LoPHarp · CipherSort
#include "appcontroller.h"
#include "crypto/container.h"

#include <cmath>
#include <QBuffer>
#include <QClipboard>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QEvent>
#include <QFileInfo>
#include <QGuiApplication>
#include <QMimeData>
#include <QSettings>
#include <QStandardPaths>

AppController::AppController(Translator *translator, QObject *parent)
    : QObject(parent)
    , m_t(translator)
{
    const QSettings s;
    m_animations = s.value("animations", true).toBool();
    m_autoLock = s.value("autoLock", 5).toInt();
    m_fontSize = s.value("fontSize", 14).toInt();
    m_zoom = std::clamp(s.value("zoom", 1.2).toDouble(), 0.8, 2.0);
    m_level = s.value("level", 1).toInt();
    m_showFiles = s.value("showFiles", true).toBool();
    m_recent = s.value("recent").toStringList();
    m_files.setRoot(s.value("folder", QDir::homePath()).toString());
    if (m_files.root().isEmpty())
        m_files.setRoot(QDir::homePath());
    connect(&m_files, &FileTree::rootChanged, this, [this] { QSettings().setValue("folder", m_files.root()); });

    const auto titles = [this] { m_sorting.setTitles(m_t->t("groupCopies").toUpper(), m_t->t("groupOther").toUpper(), m_t->language()); };
    connect(m_t, &Translator::languageChanged, this, titles);
    titles();

    m_statsDelay.setSingleShot(true);
    m_statsDelay.setInterval(120);
    connect(&m_statsDelay, &QTimer::timeout, this, &AppController::updateStats);

    connect(&m_sorting, &SortTool::applied, this, [this](int, int after, int, int dropped) {
        if (dropped)
            say("good", "toastSortedDropped", after, dropped);
        else
            say("good", "toastSorted", after);
    });
    connect(&m_links, &LinkTool::opened, this, [this](int n) { say("good", "toastLinksOpened", n); });
    connect(&m_links, &LinkTool::openFailed, this, [this] { say("bad", "toastLinksFailed"); });
    connect(&m_batch, &Batch::finished, this, [this](int done, int failed) {
        if (failed)
            say("bad", "toastBatchFailed", failed, done);
        else
            say("good", "toastBatchDone", done);
    });

    m_idle.start();
    m_idleCheck.setInterval(5000);
    connect(&m_idleCheck, &QTimer::timeout, this, &AppController::checkIdle);
    m_idleCheck.start();
    if (qApp)
        qApp->installEventFilter(this);
}

QString AppController::version() const
{
    return QCoreApplication::applicationVersion();
}

void AppController::say(const char *kind, const QString &key, const QVariant &a, const QVariant &b)
{
    emit toast(kind, m_t->t(key, a, b));
}

// -- documents ----------------------------------------------------------

Document *AppController::add()
{
    auto *d = new Document(this);
    connect(d, &Document::failed, this, [this, d](int p) {
        setCurrentIndex(int(m_documents.indexOf(d))); // the question must be about what is on the screen
        emit problem(p);
    });
    connect(d, &Document::saved, this, [this, d] {
        remember(d->path());
        say("good", "toastSaved");
    });
    connect(d, &Document::locked, this, [this, d] {
        remember(d->path());
        say("good", "toastLocked");
    });
    connect(d, &Document::decrypted, this, [this, d] {
        remember(d->path());
        say("good", "toastDecrypted");
    });
    connect(d, &Document::originalRemoved, this, [this] { say("info", "toastOriginalRemoved"); });
    connect(d, &Document::originalKept, this, [this](const QString &path) { say("info", "toastOriginalKept", QFileInfo(path).fileName()); });
    connect(d, &Document::oldFormatOpened, this, [this](int leaked) { say("bad", "toastOldFormat", leaked); });
    connect(d, &Document::textChanged, this, [this, d] {
        if (d == current())
            m_statsDelay.start();
    });
    m_documents << d;
    return d;
}

void AppController::open(const QString &path)
{
    const QString full = QFileInfo(path).absoluteFilePath();
    for (int i = 0; i < m_documents.size(); ++i) {
        if (m_documents[i]->path() == full) {
            setCurrentIndex(i);
            return;
        }
    }
    auto probe = std::make_unique<Document>();
    const Document::Problem p = probe->load(full);
    if (p != Document::NoProblem) {
        if (p == Document::IsBinary) {
            m_batch.addPaths({full});
            say("info", "toastBinary", QFileInfo(full).fileName());
            emit binaryAdded();
        } else {
            say("bad", "problem" + QString::number(p));
        }
        return;
    }
    probe.reset();
    // an untouched empty tab is replaced
    Document *empty = current();
    if (empty && (!empty->path().isEmpty() || empty->isModified() || empty->lines() != QStringList{QString()}))
        empty = nullptr;
    Document *d = empty ? empty : add();
    d->load(full);
    remember(full);
    emit documentsChanged();
    m_current = int(m_documents.indexOf(d));
    bind();
}

void AppController::openUrl(const QUrl &url)
{
    if (url.isLocalFile())
        open(url.toLocalFile());
}

void AppController::openUrls(const QList<QUrl> &urls)
{
    for (const QUrl &url : urls) {
        if (!url.isLocalFile())
            continue;
        if (QFileInfo(url.toLocalFile()).isDir())
            m_files.setRoot(url.toLocalFile());
        else
            open(url.toLocalFile());
    }
}

void AppController::newDocument()
{
    Document *d = add();
    d->setUntitledNumber(++m_untitled);
    d->newFile();
    emit documentsChanged();
    m_current = int(m_documents.size()) - 1;
    bind();
}

void AppController::close(int index)
{
    if (index < 0 || index >= m_documents.size())
        return;
    Document *d = m_documents.takeAt(index);
    if (m_current > index || m_current >= m_documents.size())
        --m_current;
    emit documentsChanged();
    bind();
    d->deleteLater();
}

void AppController::bind()
{
    Document *d = current();
    m_sorting.setDocument(d);
    m_search.setDocument(d);
    m_links.setDocument(d);
    m_cipher.setDocument(d);
    updateStats();
    emit currentChanged();
}

void AppController::setCurrentIndex(int index)
{
    if (index == m_current || index < 0 || index >= m_documents.size())
        return;
    m_current = index;
    bind();
}

QList<QObject *> AppController::documentObjects() const
{
    return QList<QObject *>(m_documents.begin(), m_documents.end());
}

bool AppController::hasUnsaved() const
{
    return std::any_of(m_documents.begin(), m_documents.end(), [](const Document *d) {
        return d->isModified() && !(d->path().isEmpty() && d->lines() == QStringList{QString()});
    });
}

void AppController::remember(const QString &path)
{
    if (path.isEmpty())
        return;
    m_recent.removeAll(path);
    m_recent.prepend(path);
    m_recent = m_recent.mid(0, 12);
    QSettings().setValue("recent", m_recent);
    emit recentChanged();
}

void AppController::saveSession()
{
    QStringList paths;
    for (const Document *d : std::as_const(m_documents))
        if (!d->path().isEmpty())
            paths << d->path();
    QSettings s;
    s.setValue("session/files", paths);
    s.setValue("session/current", current() ? current()->path() : QString());
}

void AppController::restoreSession()
{
    const QSettings s;
    for (const QString &path : s.value("session/files").toStringList()) {
        Document probe; // a file that stopped being text is left alone, not queued again
        if (QFileInfo::exists(path) && probe.load(path) == Document::NoProblem)
            open(path);
    }
    const QString last = s.value("session/current").toString();
    for (int i = 0; i < m_documents.size(); ++i)
        if (m_documents[i]->path() == last)
            setCurrentIndex(i);
}

bool AppController::exists(const QString &path) const
{
    return QFileInfo::exists(path);
}

QString AppController::shortPath(const QString &path) const
{
    const QString home = QDir::homePath();
    return path.startsWith(home + '/') ? '~' + path.mid(home.size()) : path;
}

void AppController::showInFolder(const QString &path)
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absolutePath()));
}

void AppController::updateStats()
{
    m_stats.clear();
    if (const Document *d = current(); d && d->state() != Document::Locked) {
        const cs::ListStats s = cs::statsOf(d->lines());
        m_stats = {{"lines", s.lines}, {"unique", s.unique}, {"links", s.links}, {"hidden", s.hidden}, {"characters", s.characters},
                   {"copies", s.lines - s.empty - s.unique}};
    }
    emit statsChanged();
}

// -- clipboard and edits ------------------------------------------------

void AppController::copy(const QString &text)
{
    if (!text.isEmpty())
        QGuiApplication::clipboard()->setText(text);
}

void AppController::cut()
{
    if (Document *d = current(); d && d->state() != Document::Locked) {
        copy(d->selectedText());
        d->removeSelected();
    }
}

void AppController::paste(int line)
{
    Document *d = current();
    const QMimeData *mime = QGuiApplication::clipboard()->mimeData();
    if (!d || !mime || !mime->hasText())
        return;
    if (d->state() != Document::Locked)
        d->insertText(line, mime->text());
}

void AppController::copyArmored()
{
    const Document *d = current();
    if (!d || d->state() != Document::Locked || d->isOldFormat())
        return;
    QFile file(d->path());
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QByteArray box = file.readAll();
    copy(QString::fromLatin1(cs::looksArmored(box) ? box : cs::toArmor(box)));
    say("good", "toastArmored");
}

void AppController::edit(const QString &name, const QString &a, const QString &b, bool onlySelected)
{
    static const QHash<QString, cs::Edit> names = {
        {"trim", cs::Edit::Trim}, {"spaces", cs::Edit::CollapseSpaces}, {"empty", cs::Edit::RemoveEmpty},
        {"lower", cs::Edit::Lower}, {"upper", cs::Edit::Upper}, {"sentence", cs::Edit::Sentence},
        {"reverse", cs::Edit::Reverse}, {"number", cs::Edit::Number}, {"around", cs::Edit::Around},
        {"cutAround", cs::Edit::CutAround}, {"split", cs::Edit::SplitBy}, {"join", cs::Edit::JoinWith},
        {"links", cs::Edit::KeepLinks}, {"emails", cs::Edit::KeepEmails}, {"phones", cs::Edit::KeepPhones},
        {"numbers", cs::Edit::KeepNumbers}, {"cleanLinks", cs::Edit::CleanLinks}, {"pdf", cs::Edit::PdfRepair}};
    Document *d = current();
    if (!d || d->state() == Document::Locked || !names.contains(name))
        return;
    const bool selected = onlySelected && d->model()->selectedCount() > 0;
    const QStringList input = d->linesOrSelected(selected);
    const auto unescape = [](QString s) { return s.replace("\\t", "\t").replace("\\n", "\n"); };
    const cs::EditResult r = cs::applyEdit(names[name], input, unescape(a), unescape(b));
    if (r.lines == input) {
        say("info", "toastNothing");
        return;
    }
    d->applyEdit(r, selected);
    say("good", "toastEdited", int(input.size()), int(r.lines.size()));
}

// -- auto-lock ----------------------------------------------------------

bool AppController::eventFilter(QObject *watched, QEvent *event)
{
    switch (event->type()) {
    case QEvent::KeyPress:
    case QEvent::MouseButtonPress:
    case QEvent::MouseMove:
    case QEvent::Wheel:
    case QEvent::TouchBegin:
        m_idle.restart();
        break;
    default:
        break;
    }
    return QObject::eventFilter(watched, event);
}

void AppController::checkIdle()
{
    if (m_autoLock > 0 && m_idle.elapsed() > qint64(m_autoLock) * 60 * 1000)
        lockAll();
}

void AppController::saveAndLock(Document *d)
{
    if (d->state() != Document::Unlocked || d->isBusy())
        return;
    if (!d->isModified()) {
        d->lock();
        return;
    }
    // unsaved work is encrypted first, then the text goes away; if saving
    // needs an answer, nothing is locked behind the user's back later
    auto *once = new QObject(d);
    connect(d, &Document::saved, once, [d, once] {
        once->deleteLater();
        d->lock();
    });
    connect(d, &Document::failed, once, &QObject::deleteLater);
    d->save();
}

void AppController::lockCurrent()
{
    if (Document *d = current())
        saveAndLock(d);
}

void AppController::lockAll()
{
    bool any = false;
    for (Document *d : std::as_const(m_documents)) {
        any = any || d->state() == Document::Unlocked;
        saveAndLock(d);
    }
    if (any)
        emit autoLocked();
}

// -- settings -----------------------------------------------------------

void AppController::setAnimations(bool on)
{
    if (on == m_animations)
        return;
    m_animations = on;
    QSettings().setValue("animations", on);
    emit settingsChanged();
}

void AppController::setAutoLock(int minutes)
{
    if (minutes == m_autoLock)
        return;
    m_autoLock = std::clamp(minutes, 0, 240);
    QSettings().setValue("autoLock", m_autoLock);
    emit settingsChanged();
}

void AppController::setZoom(qreal zoom)
{
    zoom = std::clamp(std::round(zoom * 20) / 20, 0.8, 2.0); // steps of 5%
    if (qFuzzyCompare(zoom, m_zoom))
        return;
    m_zoom = zoom;
    QSettings().setValue("zoom", zoom);
    emit settingsChanged();
}

void AppController::setFontSize(int size)
{
    size = std::clamp(size, 10, 28);
    if (size == m_fontSize)
        return;
    m_fontSize = size;
    QSettings().setValue("fontSize", size);
    emit settingsChanged();
}

void AppController::setLevel(int level)
{
    if (level == m_level)
        return;
    m_level = std::clamp(level, 0, 2);
    QSettings().setValue("level", m_level);
    emit settingsChanged();
}

void AppController::setShowFiles(bool on)
{
    if (on == m_showFiles)
        return;
    m_showFiles = on;
    QSettings().setValue("showFiles", on);
    emit settingsChanged();
}
