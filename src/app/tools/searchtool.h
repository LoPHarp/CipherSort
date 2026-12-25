// LoPHarp · CipherSort
#pragma once
#include <QtQml/qqmlregistration.h>
#include "text/edits.h"

#include <QObject>
#include <QPointer>
#include <QTimer>

class Document;

class SearchTool : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Owned by the app")
    Q_PROPERTY(QString text READ text WRITE setText NOTIFY optionsChanged)
    Q_PROPERTY(bool matchCase READ matchCase WRITE setMatchCase NOTIFY optionsChanged)
    Q_PROPERTY(bool wholeWord READ wholeWord WRITE setWholeWord NOTIFY optionsChanged)
    Q_PROPERTY(bool pattern READ pattern WRITE setPattern NOTIFY optionsChanged)
    Q_PROPERTY(bool onlyMatches READ onlyMatches WRITE setOnlyMatches NOTIFY optionsChanged)
    Q_PROPERTY(int count READ count NOTIFY found)
    Q_PROPERTY(int current READ current NOTIFY found)
    Q_PROPERTY(int currentLine READ currentLine NOTIFY found)
    Q_PROPERTY(int lineCount READ lineCount NOTIFY found)
    Q_PROPERTY(QString error READ error NOTIFY found)
public:
    explicit SearchTool(QObject *parent = nullptr);
    void setDocument(Document *document);

    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    Q_INVOKABLE void selectAll();
    Q_INVOKABLE int replaceAll(const QString &with);
    Q_INVOKABLE void close();

    QString text() const { return m_options.text; }
    void setText(const QString &v) { set(m_options.text, v); }
    bool matchCase() const { return m_options.matchCase; }
    void setMatchCase(bool v) { set(m_options.matchCase, v); }
    bool wholeWord() const { return m_options.wholeWord; }
    void setWholeWord(bool v) { set(m_options.wholeWord, v); }
    bool pattern() const { return m_options.pattern; }
    void setPattern(bool v) { set(m_options.pattern, v); }
    bool onlyMatches() const { return m_onlyMatches; }
    void setOnlyMatches(bool v) { set(m_onlyMatches, v); }
    int count() const { return int(m_matches.size()); }
    int current() const { return m_current; }
    int currentLine() const { return m_current >= 0 ? m_matches[m_current].line : -1; }
    int lineCount() const;
    QString error() const { return m_error; }

signals:
    void optionsChanged();
    void found();
    void jump(int line);

private:
    template<typename T>
    void set(T &field, const T &value)
    {
        if (field == value)
            return;
        field = value;
        emit optionsChanged();
        m_delay.start();
    }
    void search(bool keepPlace);

    QPointer<Document> m_document;
    cs::SearchOptions m_options;
    bool m_onlyMatches = false;
    QList<cs::Match> m_matches;
    int m_current = -1;
    QString m_error;
    QTimer m_delay;
};
