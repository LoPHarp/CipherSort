// LoPHarp · CipherSort
#include "translator.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QVariant>
#include <cmath>

Translator::Translator(QObject *parent)
    : QObject(parent)
{
}

QString Translator::systemLanguage()
{
    for (const QString &name : QLocale::system().uiLanguages())
        for (const QString &code : codes())
            if (name.startsWith(code, Qt::CaseInsensitive))
                return code;
    return "en";
}

void Translator::setLanguage(const QString &code)
{
    if (code == m_language || !codes().contains(code))
        return;
    QFile file(":/i18n/" + code + ".json");
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QJsonObject o = QJsonDocument::fromJson(file.readAll()).object();
    m_texts.clear();
    for (auto it = o.begin(); it != o.end(); ++it)
        m_texts.insert(it.key(), it.value().toString());
    m_language = code;
    ++m_revision;
    emit languageChanged();
}

int Translator::pluralForm(const QString &language, qint64 n)
{
    n = std::llabs(n);
    if (language != "ru" && language != "uk")
        return n == 1 ? 0 : 1;
    if (n % 10 == 1 && n % 100 != 11)
        return 0;
    if (n % 10 >= 2 && n % 10 <= 4 && (n % 100 < 12 || n % 100 > 14))
        return 1;
    return 2;
}

QString Translator::number(double value) const
{
    QString s = QString::number(std::llround(std::fabs(value)));
    for (qsizetype i = s.size() - 3; i > 0; i -= 3)
        s.insert(i, QChar(0x202F));
    return value < 0 ? QChar(0x2212) + s : s;
}

QString Translator::decimal(double value, int digits) const
{
    const QString s = QString::number(value, 'f', digits);
    return m_language == "en" ? s : QString(s).replace('.', ',');
}

QString Translator::size(double bytes) const
{
    static const char *units[] = {"unitB", "unitKB", "unitMB", "unitGB"};
    int u = 0;
    while (bytes >= 1024 && u < 3) {
        bytes /= 1024;
        ++u;
    }
    return decimal(bytes, u == 0 || bytes >= 100 ? 0 : 1) + QChar(0x00A0) + m_texts.value(units[u]);
}

QString Translator::t(const QString &key, const QVariant &a, const QVariant &b, const QVariant &c) const
{
    const auto it = m_texts.constFind(key);
    if (it == m_texts.cend())
        return key;
    QString text = *it;
    if (text.contains('|')) {
        const QStringList forms = text.split('|');
        text = forms.value(pluralForm(m_language, a.toLongLong()), forms.last());
    }
    const QVariant *args[] = {&a, &b, &c};
    for (int i = 0; i < 3; ++i) {
        if (!args[i]->isValid())
            continue;
        const int type = args[i]->typeId();
        const bool isNumber = type == QMetaType::Int || type == QMetaType::LongLong || type == QMetaType::Double;
        text.replace('{' + QString::number(i) + '}', isNumber ? number(args[i]->toDouble()) : args[i]->toString());
    }
    return text;
}
