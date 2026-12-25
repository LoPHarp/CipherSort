// LoPHarp · CipherSort
#include "model/filetree.h"

#include <QCollator>
#include <QDir>
#include <QFileInfo>
#include <algorithm>

FileTree::FileTree(QObject *parent)
    : QAbstractListModel(parent)
{
    m_delay.setSingleShot(true);
    m_delay.setInterval(200);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, [this] { m_delay.start(); });
    connect(&m_delay, &QTimer::timeout, this, &FileTree::rebuild);
}

int FileTree::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_nodes.size());
}

QHash<int, QByteArray> FileTree::roleNames() const
{
    return {{NameRole, "name"}, {PathRole, "path"}, {DepthRole, "depth"}, {FolderRole, "folder"}, {OpenRole, "open"}, {EncryptedRole, "encrypted"}};
}

QVariant FileTree::data(const QModelIndex &index, int role) const
{
    if (index.row() < 0 || index.row() >= m_nodes.size())
        return {};
    const Node &n = m_nodes[index.row()];
    switch (role) {
    case NameRole: return n.name;
    case PathRole: return n.path;
    case DepthRole: return n.depth;
    case FolderRole: return n.folder;
    case OpenRole: return n.open;
    case EncryptedRole: return !n.folder && n.name.endsWith(".csort", Qt::CaseInsensitive);
    }
    return {};
}

QString FileTree::rootName() const
{
    const QString name = QDir(m_root).dirName();
    return name.isEmpty() ? m_root : name;
}

QList<FileTree::Node> FileTree::children(const QString &path, int depth) const
{
    QFileInfoList entries = QDir(path).entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot, QDir::NoSort);
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(entries.begin(), entries.end(), [&](const QFileInfo &a, const QFileInfo &b) {
        return a.isDir() != b.isDir() ? a.isDir() : collator.compare(a.fileName(), b.fileName()) < 0;
    });
    QList<Node> nodes;
    for (const QFileInfo &e : entries) {
        if (!m_filter.isEmpty() && !e.isDir() && !e.fileName().contains(m_filter, Qt::CaseInsensitive))
            continue;
        nodes << Node{e.fileName(), e.absoluteFilePath(), depth, e.isDir(), false};
        if (nodes.size() >= 5000)
            break;
    }
    return nodes;
}

void FileTree::setRoot(const QString &path)
{
    const QString clean = QDir(path).absolutePath();
    if (clean == m_root || !QFileInfo(clean).isDir())
        return;
    m_root = clean;
    emit rootChanged();
    rebuild();
}

void FileTree::setFilter(const QString &text)
{
    if (text == m_filter)
        return;
    m_filter = text;
    emit filterChanged();
    rebuild();
}

void FileTree::rebuild()
{
    beginResetModel();
    m_nodes = children(m_root, 0);
    for (int i = 0; i < m_nodes.size(); ++i) {
        if (m_nodes[i].folder && m_open.contains(m_nodes[i].path)) {
            m_nodes[i].open = true;
            const QList<Node> inside = children(m_nodes[i].path, m_nodes[i].depth + 1);
            for (int k = 0; k < inside.size(); ++k)
                m_nodes.insert(i + 1 + k, inside[k]);
        }
    }
    endResetModel();
    watch();
}

void FileTree::watch()
{
    if (!m_watcher.directories().isEmpty())
        m_watcher.removePaths(m_watcher.directories());
    QStringList paths{m_root};
    for (const Node &n : m_nodes)
        if (n.open)
            paths << n.path;
    m_watcher.addPaths(paths);
}

void FileTree::toggle(int row)
{
    if (row < 0 || row >= m_nodes.size() || !m_nodes[row].folder)
        return;
    m_nodes[row].open ? collapse(row) : expand(row);
    watch();
}

void FileTree::expand(int row)
{
    Node &n = m_nodes[row];
    const QList<Node> inside = children(n.path, n.depth + 1);
    n.open = true;
    if (!m_open.contains(n.path))
        m_open << n.path;
    emit dataChanged(index(row), index(row), {OpenRole});
    if (inside.isEmpty())
        return;
    beginInsertRows({}, row + 1, row + int(inside.size()));
    for (int k = 0; k < inside.size(); ++k)
        m_nodes.insert(row + 1 + k, inside[k]);
    endInsertRows();
}

void FileTree::collapse(int row)
{
    const int depth = m_nodes[row].depth;
    m_nodes[row].open = false;
    m_open.removeAll(m_nodes[row].path);
    emit dataChanged(index(row), index(row), {OpenRole});
    int end = row + 1;
    while (end < m_nodes.size() && m_nodes[end].depth > depth)
        ++end;
    if (end == row + 1)
        return;
    beginRemoveRows({}, row + 1, end - 1);
    m_nodes.remove(row + 1, end - row - 1);
    endRemoveRows();
}

void FileTree::up()
{
    QDir dir(m_root);
    if (dir.cdUp())
        setRoot(dir.absolutePath());
}

int FileTree::reveal(const QString &path)
{
    if (!path.startsWith(m_root + '/') && m_root != "/")
        return -1;
    for (int row = 0; row < m_nodes.size(); ++row) {
        if (m_nodes[row].path == path)
            return row;
        if (m_nodes[row].folder && path.startsWith(m_nodes[row].path + '/') && !m_nodes[row].open)
            expand(row);
    }
    watch();
    return -1;
}

void FileTree::refresh()
{
    rebuild();
}
