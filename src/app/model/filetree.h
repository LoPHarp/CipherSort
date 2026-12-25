// LoPHarp · CipherSort
#pragma once
#include <QtQml/qqmlregistration.h>
#include <QAbstractListModel>
#include <QFileSystemWatcher>
#include <QList>
#include <QTimer>

// The folder panel: a tree kept as a flat list, folders open in place.
class FileTree : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Owned by the app")
    Q_PROPERTY(QString root READ root WRITE setRoot NOTIFY rootChanged)
    Q_PROPERTY(QString rootName READ rootName NOTIFY rootChanged)
    Q_PROPERTY(QString filter READ filter WRITE setFilter NOTIFY filterChanged)
public:
    enum Role { NameRole = Qt::UserRole + 1, PathRole, DepthRole, FolderRole, OpenRole, EncryptedRole };
    explicit FileTree(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString root() const { return m_root; }
    QString rootName() const;
    void setRoot(const QString &path);
    QString filter() const { return m_filter; }
    void setFilter(const QString &text);

    Q_INVOKABLE void toggle(int row);
    Q_INVOKABLE void up();
    Q_INVOKABLE int reveal(const QString &path); // opens the folders on the way, -1 when outside
    Q_INVOKABLE void refresh();

signals:
    void rootChanged();
    void filterChanged();

private:
    struct Node
    {
        QString name;
        QString path;
        int depth = 0;
        bool folder = false;
        bool open = false;
    };
    QList<Node> children(const QString &path, int depth) const;
    void expand(int row);
    void collapse(int row);
    void rebuild();
    void watch();

    QString m_root;
    QString m_filter;
    QList<Node> m_nodes;
    QStringList m_open;
    QFileSystemWatcher m_watcher;
    QTimer m_delay;
};
