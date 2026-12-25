// LoPHarp · CipherSort
#include "tools/ciphertool.h"
#include "crypto/passwords.h"
#include "model/document.h"

#include <QFile>
#include <algorithm>
#include <array>
#include <cmath>

CipherTool::CipherTool(QObject *parent)
    : QObject(parent)
    , m_histogram(256, 0.f)
{
    m_delay.setSingleShot(true);
    m_delay.setInterval(150);
    connect(&m_delay, &QTimer::timeout, this, &CipherTool::refresh);
}

void CipherTool::setDocument(Document *document)
{
    if (m_document)
        disconnect(m_document, nullptr, this, nullptr);
    m_document = document;
    if (document) {
        connect(document, &Document::textChanged, this, [this] { if (m_active) m_delay.start(); });
        connect(document, &Document::stateChanged, this, [this] { if (m_active) m_delay.start(); });
    }
    refresh();
}

void CipherTool::setActive(bool active)
{
    if (m_active == active)
        return;
    m_active = active;
    emit activeChanged();
    if (active)
        refresh();
}

void CipherTool::refresh()
{
    if (!m_document || !m_active)
        return;
    constexpr qint64 kEnough = 4 * 1024 * 1024;
    if (m_document->state() == Document::Locked) {
        QFile file(m_document->path());
        measure(file.open(QIODevice::ReadOnly) ? file.read(kEnough) : QByteArray());
    } else {
        measure(m_document->bytes().left(kEnough));
    }
}

void CipherTool::measure(const QByteArray &bytes)
{
    std::array<qint64, 256> counts{};
    for (const char c : bytes)
        ++counts[static_cast<unsigned char>(c)];
    const qint64 most = *std::max_element(counts.begin(), counts.end());
    m_entropy = 0;
    for (std::size_t i = 0; i < 256; ++i) {
        m_histogram[i] = most ? float(double(counts[i]) / double(most)) : 0.f;
        if (counts[i]) {
            const double p = double(counts[i]) / double(bytes.size());
            m_entropy -= p * std::log2(p);
        }
    }
    emit printChanged();
}

double CipherTool::bits(const QString &password) const
{
    return cs::passwordBits(password);
}

static double secondsFor(double bits, int level)
{
    const cs::KdfParams p = level <= 0 ? cs::KdfParams::fast() : level == 1 ? cs::KdfParams::strong() : cs::KdfParams::maximum();
    return cs::crackSeconds(bits, p);
}

int CipherTool::crackScale(double bits, int level) const
{
    const double s = secondsFor(bits, level);
    const double year = 365.25 * 86400;
    return s < 60 ? 0 : s < 3600 ? 1 : s < 86400 ? 2 : s < year ? 3 : s < 1000 * year ? 4 : s < 1e6 * year ? 5 : 6;
}

double CipherTool::crackAmount(double bits, int level) const
{
    static const double unit[] = {1, 60, 3600, 86400, 365.25 * 86400, 365.25 * 86400e3, 365.25 * 86400e6};
    return std::max(1.0, std::floor(secondsFor(bits, level) / unit[crackScale(bits, level)]));
}

QString CipherTool::randomPassword(int length, bool symbols) const
{
    cs::PasswordOptions o;
    o.length = length;
    o.symbols = symbols;
    return cs::generatePassword(o);
}

QString CipherTool::randomPhrase(int words) const
{
    return cs::generatePhrase(words);
}
