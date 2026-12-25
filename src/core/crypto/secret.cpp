// LoPHarp · CipherSort
#include "crypto/secret.h"

#include <sodium.h>
#include <cstring>
#include <new>
#include <utility>

namespace cs {

bool initCrypto()
{
    static const bool ready = sodium_init() >= 0;
    return ready;
}

SecretBytes::SecretBytes(std::size_t size)
    : m_size(size)
{
    initCrypto();
    // sodium_malloc(0) is allowed but unusable, keep one byte for the empty case
    m_data = static_cast<unsigned char *>(sodium_malloc(size ? size : 1));
    if (!m_data)
        throw std::bad_alloc();
}

SecretBytes::~SecretBytes()
{
    clear();
}

SecretBytes::SecretBytes(SecretBytes &&other) noexcept
    : m_data(std::exchange(other.m_data, nullptr))
    , m_size(std::exchange(other.m_size, 0))
{
}

SecretBytes &SecretBytes::operator=(SecretBytes &&other) noexcept
{
    if (this != &other) {
        clear();
        m_data = std::exchange(other.m_data, nullptr);
        m_size = std::exchange(other.m_size, 0);
    }
    return *this;
}

SecretBytes SecretBytes::copy() const
{
    if (isNull())
        return {};
    SecretBytes result(m_size);
    std::memcpy(result.data(), m_data, m_size);
    return result;
}

void SecretBytes::clear()
{
    if (m_data)
        sodium_free(m_data); // wipes before freeing
    m_data = nullptr;
    m_size = 0;
}

SecretBytes passwordBytes(const QString &password)
{
    QString normal = password.normalized(QString::NormalizationForm_C);
    QByteArray utf8 = normal.toUtf8();
    SecretBytes result(std::size_t(utf8.size()));
    std::memcpy(result.data(), utf8.constData(), std::size_t(utf8.size()));
    wipe(utf8);
    if (normal.constData() != password.constData())
        wipe(normal);
    return result;
}

QByteArray randomBytes(int size)
{
    initCrypto();
    QByteArray result(size, Qt::Uninitialized);
    randombytes_buf(result.data(), std::size_t(size));
    return result;
}

void wipe(QByteArray &bytes)
{
    if (!bytes.isEmpty())
        sodium_memzero(bytes.data(), std::size_t(bytes.size()));
    bytes.clear();
}

void wipe(QString &text)
{
    if (!text.isEmpty())
        sodium_memzero(text.data(), std::size_t(text.size()) * sizeof(QChar));
    text.clear();
}

}
