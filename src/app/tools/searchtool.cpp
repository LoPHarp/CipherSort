// LoPHarp · CipherSort
#include "tools/searchtool.h"
#include "model/document.h"

SearchTool::SearchTool(QObject *parent)
    : QObject(parent)
{
    m_delay.setSingleShot(true);
    m_delay.setInterval(80);
    connect(&m_delay, &QTimer::timeout, this, [this] { search(false); });
}

void SearchTool::setDocument(Document *document)
{
    if (m_document)
        disconnect(m_document, nullptr, this, nullptr);
    m_document = document;
    if (document)
        connect(document, &Document::textChanged, this, [this] {
            if (!m_options.text.isEmpty())
                search(true);
        });
    if (!m_options.text.isEmpty())
        search(false);
}

void SearchTool::search(bool keepPlace)
{
    if (!m_document || m_document->state() == Document::Locked) {
        m_matches.clear();
    } else {
        m_matches = cs::findAll(m_document->lines(), m_options, &m_error);
        m_document->model()->setMatches(m_matches, m_onlyMatches && !m_options.text.isEmpty());
    }
    if (m_matches.isEmpty())
        m_current = -1;
    else if (!keepPlace || m_current < 0)
        m_current = 0;
    else
        m_current = std::min(m_current, int(m_matches.size()) - 1);
    emit found();
    if (m_current >= 0 && !keepPlace)
        emit jump(currentLine());
}

void SearchTool::next()
{
    if (m_matches.isEmpty())
        return;
    m_current = (m_current + 1) % int(m_matches.size());
    emit found();
    emit jump(currentLine());
}

void SearchTool::previous()
{
    if (m_matches.isEmpty())
        return;
    m_current = (m_current - 1 + int(m_matches.size())) % int(m_matches.size());
    emit found();
    emit jump(currentLine());
}

int SearchTool::lineCount() const
{
    int lines = 0, last = -1;
    for (const cs::Match &m : m_matches)
        if (m.line != last)
            ++lines, last = m.line;
    return lines;
}

void SearchTool::selectAll()
{
    if (!m_document)
        return;
    QList<int> lines;
    for (const cs::Match &m : m_matches)
        if (lines.isEmpty() || lines.last() != m.line)
            lines << m.line;
    m_document->model()->selectLines(lines);
}

int SearchTool::replaceAll(const QString &with)
{
    return m_document && !m_options.text.isEmpty() ? m_document->applyReplace(m_options, with) : 0;
}

void SearchTool::close()
{
    m_delay.stop();
    m_options.text.clear();
    m_onlyMatches = false;
    m_matches.clear();
    m_current = -1;
    m_error.clear();
    if (m_document && m_document->state() != Document::Locked)
        m_document->model()->setMatches({}, false);
    emit optionsChanged();
    emit found();
}
