// LoPHarp · CipherSort
#include "model/history.h"

namespace {
constexpr int kMaxSteps = 300;
constexpr qint64 kMaxLines = 20'000'000;

void splice(QStringList *lines, int at, int remove, const QStringList &insert)
{
    if (remove == insert.size()) {
        for (int i = 0; i < remove; ++i)
            (*lines)[at + i] = insert[i];
        return;
    }
    QStringList result;
    result.reserve(lines->size() - remove + insert.size());
    result << lines->mid(0, at) << insert << lines->mid(at + remove);
    *lines = std::move(result);
}
}

void History::reset(Kind kind, int count)
{
    m_steps.clear();
    Step s;
    s.kind = kind;
    s.count = count;
    s.when = QDateTime::currentDateTime();
    m_steps.push_back(std::move(s));
    m_position = 0;
    m_saved = 0;
}

void History::push(Step step)
{
    while (canRedo())
        m_steps.pop_back();
    if (m_saved > m_position)
        m_saved = -1; // the saved state was on the branch that is gone
    step.when = QDateTime::currentDateTime();
    m_steps.push_back(std::move(step));
    ++m_position;
    trimToBudget();
}

bool History::extendTyping(int line, const QString &text)
{
    if (m_position == 0 || canRedo() || m_saved == m_position)
        return false;
    Step &s = m_steps.back();
    if (s.kind != Kind::Typed || s.at != line || s.after.size() != 1 || s.when.secsTo(QDateTime::currentDateTime()) > 5)
        return false;
    s.after = QStringList{text};
    s.when = QDateTime::currentDateTime();
    return true;
}

void History::undo(QStringList *lines)
{
    if (!canUndo())
        return;
    const Step &s = m_steps[std::size_t(m_position)];
    if (s.whole)
        *lines = s.before;
    else
        splice(lines, s.at, int(s.after.size()), s.before);
    --m_position;
}

void History::redo(QStringList *lines)
{
    if (!canRedo())
        return;
    ++m_position;
    const Step &s = m_steps[std::size_t(m_position)];
    if (s.whole)
        *lines = s.after;
    else
        splice(lines, s.at, int(s.before.size()), s.after);
}

void History::clear()
{
    reset(Kind::Opened, 0);
}

void History::trimToBudget()
{
    qint64 total = 0;
    for (const Step &s : m_steps)
        total += s.before.size() + s.after.size();
    while (int(m_steps.size()) > 2 && (int(m_steps.size()) > kMaxSteps || total > kMaxLines)) {
        // the oldest reachable state becomes the start of the list
        const Step &gone = m_steps[1];
        total -= gone.before.size() + gone.after.size();
        m_steps[0].when = gone.when;
        m_steps[0].kind = gone.kind;
        m_steps[0].count = gone.count;
        m_steps.erase(m_steps.begin() + 1);
        --m_position;
        m_saved = m_saved > 0 ? m_saved - 1 : -1;
    }
}
