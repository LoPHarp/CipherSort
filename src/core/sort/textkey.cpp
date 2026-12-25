#include "sort/textkey.h"

#ifdef Q_OS_WIN
#include <QLocale>
#include <string>
#include <windows.h>
#endif

namespace cs {

#ifdef Q_OS_WIN
TextKey textKey(const QCollator &collator, const QString &text)
{
    if (text.isEmpty())
        return {};
    const std::wstring locale = collator.locale().name(QLocale::TagSeparator::Dash).toStdWString();
    DWORD flags = LCMAP_SORTKEY;
    if (collator.caseSensitivity() == Qt::CaseInsensitive)
        flags |= NORM_IGNORECASE;
    if (collator.numericMode())
        flags |= SORT_DIGITSASNUMBERS;
    const auto make = [&](QByteArray *key) {
        // for a sort key the size is in bytes
        return LCMapStringEx(locale.c_str(), flags, reinterpret_cast<const wchar_t *>(text.utf16()), int(text.size()),
                             key ? reinterpret_cast<wchar_t *>(key->data()) : nullptr, key ? int(key->size()) : 0,
                             nullptr, nullptr, 0);
    };
    QByteArray key(make(nullptr), Qt::Uninitialized);
    key.resize(make(&key));
    return key;
}
#else
TextKey textKey(const QCollator &collator, const QString &text)
{
    return collator.sortKey(text);
}
#endif

} // namespace cs
