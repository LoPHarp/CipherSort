// LoPHarp · CipherSort
#pragma once
#include <QByteArray>
#include <QString>
#include <cstddef>

namespace cs {

// Must succeed before anything else in this folder is used.
bool initCrypto();

// Fixed-size secret in guarded memory: never swapped out where the system
// allows it, wiped when destroyed. Move only.
class SecretBytes
{
public:
    SecretBytes() = default;
    explicit SecretBytes(std::size_t size);
    ~SecretBytes();
    SecretBytes(SecretBytes &&other) noexcept;
    SecretBytes &operator=(SecretBytes &&other) noexcept;
    SecretBytes(const SecretBytes &) = delete;
    SecretBytes &operator=(const SecretBytes &) = delete;

    unsigned char *data() { return m_data; }
    const unsigned char *data() const { return m_data; }
    std::size_t size() const { return m_size; }
    bool isNull() const { return m_data == nullptr; }
    SecretBytes copy() const;
    void clear();

private:
    unsigned char *m_data = nullptr;
    std::size_t m_size = 0;
};

// Passwords are compared as the user sees them, so "й" typed on another
// system must give the same bytes: normalise before encoding.
SecretBytes passwordBytes(const QString &password);

QByteArray randomBytes(int size);
void wipe(QByteArray &bytes);
void wipe(QString &text);

}
