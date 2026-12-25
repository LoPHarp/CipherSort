// LoPHarp · CipherSort
#pragma once
#include <QtQml/qqmlregistration.h>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <vector>

class Document;

// The protection panel: rates the password, makes new ones and measures how
// readable the bytes of the document are.
class CipherTool : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Owned by the app")
    Q_PROPERTY(double entropy READ entropy NOTIFY printChanged)
    Q_PROPERTY(bool active READ isActive WRITE setActive NOTIFY activeChanged)
public:
    explicit CipherTool(QObject *parent = nullptr);
    void setDocument(Document *document);

    Q_INVOKABLE double bits(const QString &password) const;
    // 0 seconds, 1 minutes, 2 hours, 3 days, 4 years, 5 thousands, 6 millions of years and more
    Q_INVOKABLE int crackScale(double bits, int level) const;
    Q_INVOKABLE double crackAmount(double bits, int level) const;
    Q_INVOKABLE QString randomPassword(int length, bool symbols) const;
    Q_INVOKABLE QString randomPhrase(int words) const;

    // 256 shares, 1.0 for the most frequent byte
    const std::vector<float> &histogram() const { return m_histogram; }
    double entropy() const { return m_entropy; } // bits per byte, 8 = pure noise
    bool isActive() const { return m_active; }
    void setActive(bool active);

signals:
    void printChanged();
    void activeChanged();

private:
    void measure(const QByteArray &bytes);
    void refresh();
    QPointer<Document> m_document;
    QTimer m_delay;
    std::vector<float> m_histogram;
    double m_entropy = 0;
    bool m_active = false;
};
