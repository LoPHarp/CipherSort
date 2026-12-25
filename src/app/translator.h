// LoPHarp · CipherSort
#pragma once
#include <QHash>
#include <QObject>
#include <QStringList>
#include <QVariant>

// Interface texts from src/app/i18n/*.json. In QML: i18n.t("save") or
// i18n.t("lines", n); switching the language updates every binding, because
// each of them reads `language` through t().
class Translator : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)
    Q_PROPERTY(int revision READ revision NOTIFY languageChanged)
public:
    explicit Translator(QObject *parent = nullptr);

    QString language() const { return m_language; }
    void setLanguage(const QString &code);
    int revision() const { return m_revision; }
    static QStringList codes() { return {"ru", "uk", "en", "el"}; }
    static QString systemLanguage();

    // {0}, {1}... are replaced; "one|few|many" forms are chosen by the first number
    Q_INVOKABLE QString t(const QString &key, const QVariant &a = QVariant(), const QVariant &b = QVariant(), const QVariant &c = QVariant()) const;
    Q_INVOKABLE QString number(double value) const;
    Q_INVOKABLE QString decimal(double value, int digits) const;
    Q_INVOKABLE QString size(double bytes) const;

    static int pluralForm(const QString &language, qint64 n);

signals:
    void languageChanged();

private:
    QString m_language;
    int m_revision = 0;
    QHash<QString, QString> m_texts;
};
