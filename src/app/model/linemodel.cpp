// LoPHarp · CipherSort
#include "model/linemodel.h"
#include "crypto/linecipher.h"
#include "sort/sorter.h"
#include "text/links.h"

#include <algorithm>

LineModel::LineModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int LineModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    if (m_isCipher)
        return int((m_bytes.size() + m_bytesPerRow - 1) / m_bytesPerRow);
    return m_isFiltered ? int(m_rows.size()) : int(m_lines.size());
}

QHash<int, QByteArray> LineModel::roleNames() const
{
    return {{TextRole, "text"}, {LineRole, "line"}, {SelectedRole, "selected"}, {KindRole, "kind"},
            {MarksRole, "marks"}, {FromRole, "fromRow"}, {GroupRole, "group"}};
}

QVariant LineModel::data(const QModelIndex &index, int role) const
{
    const int row = index.row();
    if (row < 0 || row >= rowCount())
        return {};
    if (m_isCipher) {
        switch (role) {
        case TextRole: {
            const QByteArray hex = m_bytes.mid(qsizetype(row) * m_bytesPerRow, m_bytesPerRow).toHex().toUpper();
            QString text;
            text.reserve(m_bytesPerRow * 3 + 4);
            for (qsizetype i = 0; i < hex.size(); i += 2) {
                if (i)
                    text += i % 16 == 0 ? QLatin1String("  ") : QLatin1String(" ");
                text += QLatin1Char(hex[i]);
                text += QLatin1Char(hex[i + 1]);
            }
            return text;
        }
        case LineRole: return row * m_bytesPerRow;
        case SelectedRole: return false;
        case KindRole: return Bytes;
        case MarksRole: return QVariantList();
        case FromRole: return -1;
        case GroupRole: return -1;
        }
        return {};
    }

    const int line = lineOfRow(row);
    switch (role) {
    case TextRole: return m_lines[line];
    case LineRole: return line;
    case SelectedRole: return bool(m_selected[std::size_t(line)]);
    case KindRole:
        if (cs::isHiddenLine(m_lines[line]))
            return Hidden;
        if (cs::isGroupHeader(m_lines[line]))
            return Header;
        return m_lines[line].size() < 4096 && !cs::findLinks(m_lines[line]).isEmpty() ? HasLink : Plain;
    case MarksRole: return m_marks.value(line);
    case FromRole: return line < m_origin.size() ? m_origin[line] : -1;
    case GroupRole: return line < m_groups.size() ? m_groups[line] : -1;
    }
    return {};
}

void LineModel::showLines(const QStringList &lines, const QList<int> &origin, const QList<int> &groups)
{
    const bool wasCipher = m_isCipher;
    beginResetModel();
    m_lines = lines;
    m_bytes.clear();
    m_isCipher = false;
    m_selected.assign(std::size_t(lines.size()), 0);
    m_selectedCount = 0;
    m_anchor = -1;
    m_marks.clear();
    m_filterWanted = m_isFiltered = false;
    m_rows.clear();
    m_origin = origin;
    m_groups = groups;
    endResetModel();
    emit countChanged();
    emit selectionChanged();
    if (wasCipher)
        emit cipherChanged();
    if (!origin.isEmpty())
        emit motionStarted();
}

void LineModel::showBytes(const QByteArray &bytes)
{
    beginResetModel();
    m_lines.clear();
    m_bytes = bytes;
    m_isCipher = true;
    m_selected.clear();
    m_selectedCount = 0;
    m_anchor = -1;
    m_marks.clear();
    m_filterWanted = m_isFiltered = false;
    m_rows.clear();
    m_origin.clear();
    m_groups.clear();
    endResetModel();
    emit countChanged();
    emit selectionChanged();
    emit cipherChanged();
}

void LineModel::setBytesPerRow(int bytes)
{
    bytes = std::clamp(bytes, 8, 64);
    if (bytes == m_bytesPerRow)
        return;
    if (m_isCipher)
        beginResetModel();
    m_bytesPerRow = bytes;
    if (m_isCipher)
        endResetModel();
    emit bytesPerRowChanged();
    emit countChanged();
}

void LineModel::changeLine(int line, const QString &text)
{
    m_lines[line] = text;
    m_marks.remove(line);
    const int row = rowOf(line);
    if (row >= 0)
        emit dataChanged(index(row), index(row), {TextRole, KindRole, MarksRole});
}

void LineModel::spliceLines(const QStringList &all, int at, int removed, int inserted)
{
    forgetMotion();
    if (m_isFiltered || !m_marks.isEmpty()) {
        // positions moved, search starts over
        m_marks.clear();
        m_filterWanted = false;
        beginResetModel();
        m_isFiltered = false;
        m_rows.clear();
        m_lines = all;
        m_selected.assign(std::size_t(all.size()), 0);
        m_selectedCount = 0;
        endResetModel();
        emit countChanged();
        emit selectionChanged();
        return;
    }
    const int same = std::min(removed, inserted);
    m_groups.clear();
    if (removed > same) {
        beginRemoveRows({}, at + same, at + removed - 1);
        m_lines = m_lines.mid(0, at + same) + m_lines.mid(at + removed);
        for (int i = at + same; i < at + removed; ++i)
            m_selectedCount -= m_selected[std::size_t(i)];
        m_selected.erase(m_selected.begin() + at + same, m_selected.begin() + at + removed);
        endRemoveRows();
    } else if (inserted > same) {
        beginInsertRows({}, at + same, at + inserted - 1);
        m_lines = all;
        m_selected.insert(m_selected.begin() + at + same, std::size_t(inserted - same), 0);
        endInsertRows();
    }
    m_lines = all;
    if (same)
        emit dataChanged(index(at), index(at + same - 1), {TextRole, KindRole, MarksRole});
    if (at < rowCount())
        emit dataChanged(index(at), index(rowCount() - 1), {LineRole});
    m_anchor = -1;
    emit countChanged();
    emit selectionChanged();
}

void LineModel::select(int line, bool on)
{
    char &flag = m_selected[std::size_t(line)];
    if (bool(flag) != on) {
        flag = on;
        m_selectedCount += on ? 1 : -1;
    }
}

void LineModel::rowsChanged(const QList<int> &roles)
{
    if (rowCount() > 0)
        emit dataChanged(index(0), index(rowCount() - 1), roles);
}

void LineModel::click(int row, bool toggle, bool range)
{
    if (m_isCipher || row < 0 || row >= rowCount())
        return;
    if (range && m_anchor >= 0 && m_anchor < rowCount()) {
        if (!toggle)
            std::fill(m_selected.begin(), m_selected.end(), 0), m_selectedCount = 0;
        for (int r = std::min(row, m_anchor); r <= std::max(row, m_anchor); ++r)
            select(lineOfRow(r), true);
    } else if (toggle) {
        select(lineOfRow(row), !m_selected[std::size_t(lineOfRow(row))]);
        m_anchor = row;
    } else {
        std::fill(m_selected.begin(), m_selected.end(), 0);
        m_selectedCount = 0;
        select(lineOfRow(row), true);
        m_anchor = row;
    }
    rowsChanged({SelectedRole});
    emit selectionChanged();
}

void LineModel::dragTo(int row)
{
    click(row, false, true);
}

void LineModel::selectAll()
{
    if (m_isCipher)
        return;
    for (int r = 0; r < rowCount(); ++r)
        select(lineOfRow(r), true);
    rowsChanged({SelectedRole});
    emit selectionChanged();
}

void LineModel::clearSelection()
{
    if (!m_selectedCount)
        return;
    std::fill(m_selected.begin(), m_selected.end(), 0);
    m_selectedCount = 0;
    rowsChanged({SelectedRole});
    emit selectionChanged();
}

void LineModel::invertSelection()
{
    for (int r = 0; r < (m_isCipher ? 0 : rowCount()); ++r) {
        const int line = lineOfRow(r);
        select(line, !m_selected[std::size_t(line)]);
    }
    rowsChanged({SelectedRole});
    emit selectionChanged();
}

int LineModel::lineAt(int row) const
{
    return m_isCipher || row < 0 || row >= rowCount() ? -1 : lineOfRow(row);
}

int LineModel::rowOf(int line) const
{
    if (m_isCipher || line < 0 || line >= m_lines.size())
        return -1;
    if (!m_isFiltered)
        return line;
    const auto it = std::lower_bound(m_rows.cbegin(), m_rows.cend(), line);
    return it != m_rows.cend() && *it == line ? int(it - m_rows.cbegin()) : -1;
}

QStringList LineModel::texts(int row, int count) const
{
    QStringList result;
    for (int r = std::max(row, 0); r < std::min(rowCount(), row + count); ++r)
        result << data(index(r), TextRole).toString();
    return result;
}

int LineModel::firstSelectedRow() const
{
    for (int r = 0; r < (m_isCipher ? 0 : rowCount()); ++r)
        if (m_selected[std::size_t(lineOfRow(r))])
            return r;
    return -1;
}

QList<int> LineModel::selectedLines() const
{
    QList<int> result;
    result.reserve(m_selectedCount);
    for (int i = 0; i < int(m_selected.size()); ++i)
        if (m_selected[std::size_t(i)])
            result << i;
    return result;
}

void LineModel::selectLines(const QList<int> &lines)
{
    if (m_isCipher)
        return;
    std::fill(m_selected.begin(), m_selected.end(), 0);
    m_selectedCount = 0;
    for (const int line : lines)
        if (line >= 0 && line < m_lines.size())
            select(line, true);
    m_anchor = lines.isEmpty() ? -1 : rowOf(lines.first());
    rowsChanged({SelectedRole});
    emit selectionChanged();
}

void LineModel::setMatches(const QList<cs::Match> &matches, bool filterToMatches)
{
    if (m_isCipher)
        return;
    m_marks.clear();
    for (const cs::Match &m : matches)
        m_marks[m.line] << m.start << m.length;
    m_filterWanted = filterToMatches;
    rebuildFilter();
    rowsChanged({MarksRole});
}

void LineModel::rebuildFilter()
{
    if (!m_filterWanted && !m_isFiltered)
        return;
    QList<int> rows = m_marks.keys();
    std::sort(rows.begin(), rows.end());
    if (m_filterWanted && m_isFiltered && rows == m_rows)
        return;
    beginResetModel();
    m_isFiltered = m_filterWanted;
    m_rows = m_filterWanted ? rows : QList<int>();
    m_anchor = -1;
    endResetModel();
    emit countChanged();
}

void LineModel::forgetMotion()
{
    m_origin.clear();
}
