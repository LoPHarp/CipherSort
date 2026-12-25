// LoPHarp · CipherSort
#pragma once
#include <QDateTime>
#include <QList>
#include <QString>
#include <QStringList>
#include <deque>

// Every change of a document is a step that can be taken back. Small edits keep
// only the touched lines, big ones (a sort) keep both whole lists; the lists
// are shared, so a step costs pointers, not text.
class History
{
public:
    enum class Kind { Opened, Typed, Inserted, Deleted, Moved, Sorted, Edited, Replaced, Hidden, Revealed };

    struct Step
    {
        Kind kind = Kind::Opened;
        int count = 0; // lines touched
        QDateTime when;
        bool whole = false;
        int at = 0;
        QStringList before;
        QStringList after;
    };

    void reset(Kind kind, int count);
    void push(Step step);
    // Typing in one line is one step, not one per word
    bool extendTyping(int line, const QString &text);

    bool canUndo() const { return m_position > 0; }
    bool canRedo() const { return m_position + 1 < int(m_steps.size()); }
    int position() const { return m_position; }
    int size() const { return int(m_steps.size()); }
    const Step &at(int i) const { return m_steps[std::size_t(i)]; }

    void undo(QStringList *lines);
    void redo(QStringList *lines);

    void markSaved() { m_saved = m_position; }
    void markUnsaved() { m_saved = -1; }
    bool isSaved() const { return m_saved == m_position; }
    void clear();

private:
    void trimToBudget();
    std::deque<Step> m_steps;
    int m_position = 0;
    int m_saved = 0;
};
