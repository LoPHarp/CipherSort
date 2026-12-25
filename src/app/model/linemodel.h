// LoPHarp · CipherSort
#pragma once
#include <QtQml/qqmlregistration.h>
#include "text/edits.h"

#include <QAbstractListModel>
#include <QByteArray>
#include <QHash>
#include <QStringList>
#include <vector>

// What the editor shows: the lines of a document, or the bytes of a locked one.
// Owns selection, search marks and the filter; the text belongs to Document.
class LineModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Owned by the app")
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int selectedCount READ selectedCount NOTIFY selectionChanged)
    Q_PROPERTY(bool cipher READ isCipher NOTIFY cipherChanged)
    Q_PROPERTY(int bytesPerRow READ bytesPerRow WRITE setBytesPerRow NOTIFY bytesPerRowChanged)
    Q_PROPERTY(bool filtered READ isFiltered NOTIFY countChanged)
public:
    enum Role { TextRole = Qt::UserRole + 1, LineRole, SelectedRole, KindRole, MarksRole, FromRole, GroupRole };
    Q_ENUM(Role)
    enum Kind { Plain, Header, Hidden, HasLink, Bytes };
    Q_ENUM(Kind)

    explicit LineModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return rowCount(); }
    int selectedCount() const { return m_selectedCount; }
    bool isCipher() const { return m_isCipher; }
    bool isFiltered() const { return m_isFiltered; }
    int bytesPerRow() const { return m_bytesPerRow; }
    void setBytesPerRow(int bytes);

    // -- text, called by Document only
    void showLines(const QStringList &lines, const QList<int> &origin = {}, const QList<int> &groups = {});
    void showBytes(const QByteArray &bytes);
    void changeLine(int line, const QString &text);
    void spliceLines(const QStringList &all, int at, int removed, int inserted);
    const QStringList &lines() const { return m_lines; }

    // -- selection, in rows as the user sees them
    Q_INVOKABLE void click(int row, bool toggle, bool range);
    Q_INVOKABLE void dragTo(int row);
    Q_INVOKABLE void selectAll();
    Q_INVOKABLE void clearSelection();
    Q_INVOKABLE void invertSelection();
    Q_INVOKABLE int lineAt(int row) const;
    Q_INVOKABLE int rowOf(int line) const;
    Q_INVOKABLE int firstSelectedRow() const;
    Q_INVOKABLE QStringList texts(int row, int count) const; // what these rows show now
    QList<int> selectedLines() const;
    void selectLines(const QList<int> &lines);

    // -- search
    void setMatches(const QList<cs::Match> &matches, bool filterToMatches);

    // Rows remember where they came from until the animation is over
    Q_INVOKABLE void forgetMotion();

signals:
    void countChanged();
    void selectionChanged();
    void cipherChanged();
    void bytesPerRowChanged();
    void motionStarted(); // rows know their old places, the view may animate

private:
    int lineOfRow(int row) const { return m_isFiltered ? m_rows[row] : row; }
    void select(int line, bool on);
    void rowsChanged(const QList<int> &roles);
    void rebuildFilter();

    QStringList m_lines;
    QByteArray m_bytes;
    int m_bytesPerRow = 16;
    bool m_isCipher = false;
    std::vector<char> m_selected;
    int m_selectedCount = 0;
    int m_anchor = -1;
    QList<int> m_origin;
    QList<int> m_groups;
    QHash<int, QVariantList> m_marks; // line: start, length, start, length...
    bool m_filterWanted = false;
    bool m_isFiltered = false;
    QList<int> m_rows;
};
