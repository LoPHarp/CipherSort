// LoPHarp · CipherSort
#pragma once
#include <QtQml/qqmlregistration.h>
#include "sort/sorter.h"

#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QVariantList>
#include <vector>

class Document;

// The sorting panel: options, a live preview of the outcome and the apply button.
class SortTool : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Owned by the app")
    Q_PROPERTY(int groupBy MEMBER m_groupBy WRITE setGroupBy NOTIFY optionsChanged)
    Q_PROPERTY(int prefixLength MEMBER m_prefixLength WRITE setPrefixLength NOTIFY optionsChanged)
    Q_PROPERTY(QString separator MEMBER m_separator WRITE setSeparator NOTIFY optionsChanged)
    Q_PROPERTY(int column MEMBER m_column WRITE setColumn NOTIFY optionsChanged)
    Q_PROPERTY(int groupOrder MEMBER m_groupOrder WRITE setGroupOrder NOTIFY optionsChanged)
    Q_PROPERTY(int orderBy MEMBER m_orderBy WRITE setOrderBy NOTIFY optionsChanged)
    Q_PROPERTY(bool descending MEMBER m_descending WRITE setDescending NOTIFY optionsChanged)
    Q_PROPERTY(int duplicates MEMBER m_duplicates WRITE setDuplicates NOTIFY optionsChanged)
    Q_PROPERTY(int sameWhen MEMBER m_sameWhen WRITE setSameWhen NOTIFY optionsChanged)
    Q_PROPERTY(bool matchCase MEMBER m_matchCase WRITE setMatchCase NOTIFY optionsChanged)
    Q_PROPERTY(bool trim MEMBER m_trim WRITE setTrim NOTIFY optionsChanged)
    Q_PROPERTY(bool dropEmpty MEMBER m_dropEmpty WRITE setDropEmpty NOTIFY optionsChanged)
    Q_PROPERTY(bool headers MEMBER m_headers WRITE setHeaders NOTIFY optionsChanged)
    Q_PROPERTY(bool onlySelected MEMBER m_onlySelected WRITE setOnlySelected NOTIFY optionsChanged)

    Q_PROPERTY(bool active READ isActive WRITE setActive NOTIFY activeChanged)
    Q_PROPERTY(int before READ before NOTIFY previewChanged)
    Q_PROPERTY(int after READ after NOTIFY previewChanged)
    Q_PROPERTY(int groupCount READ groupCount NOTIFY previewChanged)
    Q_PROPERTY(int duplicateCount READ duplicateCount NOTIFY previewChanged)
    Q_PROPERTY(int movedCount READ movedCount NOTIFY previewChanged)
    Q_PROPERTY(bool changes READ changes NOTIFY previewChanged)
    Q_PROPERTY(QVariantList groups READ groups NOTIFY previewChanged)
public:
    struct Strand
    {
        float from = 0;     // 0..1, place in the list before
        float to = 0;       // 0..1, place after
        int group = -1;
        bool dropped = false;
    };

    explicit SortTool(QObject *parent = nullptr);
    void setDocument(Document *document);
    void setTitles(const QString &duplicates, const QString &other, const QString &locale);

    Q_INVOKABLE void apply();
    Q_INVOKABLE void preset(const QString &name);
    Q_INVOKABLE void refresh();

    const std::vector<Strand> &strands() const { return m_strands; }
    bool isActive() const { return m_active; }
    void setActive(bool active);
    int before() const { return m_before; }
    int after() const { return m_after; }
    int groupCount() const;
    int duplicateCount() const { return m_result.duplicates; }
    int movedCount() const { return m_moved; }
    bool changes() const { return m_changes; }
    QVariantList groups() const;

    void setGroupBy(int v) { set(m_groupBy, v); }
    void setPrefixLength(int v) { set(m_prefixLength, v); }
    void setSeparator(const QString &v) { set(m_separator, v); }
    void setColumn(int v) { set(m_column, v); }
    void setGroupOrder(int v) { set(m_groupOrder, v); }
    void setOrderBy(int v);
    void setDescending(bool v) { set(m_descending, v); }
    void setDuplicates(int v) { set(m_duplicates, v); }
    void setSameWhen(int v) { set(m_sameWhen, v); }
    void setMatchCase(bool v) { set(m_matchCase, v); }
    void setTrim(bool v) { set(m_trim, v); }
    void setDropEmpty(bool v) { set(m_dropEmpty, v); }
    void setHeaders(bool v) { set(m_headers, v); }
    void setOnlySelected(bool v) { set(m_onlySelected, v); }

signals:
    void optionsChanged();
    void activeChanged();
    void previewChanged();
    void applied(int before, int after, int groups, int dropped);

private:
    template<typename T>
    void set(T &field, const T &value)
    {
        if (field == value)
            return;
        field = value;
        emit optionsChanged();
        refresh();
    }
    cs::SortOptions options() const;
    bool useSelection() const;
    void recompute();
    void take(const QStringList &input, const cs::SortResult &result);

    int m_groupBy = 0, m_prefixLength = 5, m_column = 1, m_groupOrder = 0, m_orderBy = 1, m_duplicates = 0, m_sameWhen = 0;
    QString m_separator = QStringLiteral(";");
    bool m_descending = false, m_matchCase = false, m_trim = true, m_dropEmpty = true, m_headers = false, m_onlySelected = false;
    quint32 m_seed = 1;
    QString m_duplicatesTitle, m_otherTitle, m_locale;

    QPointer<Document> m_document;
    QTimer m_delay;
    bool m_active = true;
    int m_generation = 0;
    cs::SortResult m_result;
    std::vector<Strand> m_strands;
    int m_before = 0, m_after = 0, m_moved = 0;
    bool m_changes = false;
};
