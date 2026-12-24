#include "items/loom.h"

#include <QSGGeometryNode>
#include <QSGVertexColorMaterial>
#include <cmath>

namespace {
constexpr int kSteps = 26;
constexpr int kRails = 4;                       // transparent, bright, bright, transparent
constexpr int kVertices = (kSteps + 1) * kRails;
constexpr int kIndices = kSteps * (kRails - 1) * 6;

float ease(float t)
{
    return t * t * (3 - 2 * t);
}
}

Loom::Loom(QQuickItem *parent)
    : QQuickItem(parent)
{
    setFlag(ItemHasContents);
    setClip(false);
}

void Loom::setSource(SortTool *source)
{
    if (source == m_source)
        return;
    if (m_source)
        disconnect(m_source, nullptr, this, nullptr);
    m_source = source;
    if (source)
        connect(source, &SortTool::previewChanged, this, &Loom::take);
    take();
    emit sourceChanged();
}

void Loom::take()
{
    m_strands = m_source ? m_source->strands() : std::vector<SortTool::Strand>();
    update();
    emit rewired();
}

void Loom::setProgress(qreal v)
{
    if (qFuzzyCompare(v, m_progress))
        return;
    m_progress = v;
    update();
    emit progressChanged();
}

void Loom::setPulse(qreal v)
{
    if (v == m_pulse)
        return;
    m_pulse = v;
    update();
    emit pulseChanged();
}

void Loom::setPalette(const QList<QColor> &colors)
{
    m_palette = colors;
    update();
    emit paletteChanged();
}

void Loom::setHighlight(int group)
{
    if (group == m_highlight)
        return;
    m_highlight = group;
    update();
    emit highlightChanged();
}

void Loom::geometryChange(const QRectF &now, const QRectF &before)
{
    QQuickItem::geometryChange(now, before);
    update();
}

QSGNode *Loom::updatePaintNode(QSGNode *old, UpdatePaintNodeData *)
{
    auto *node = static_cast<QSGGeometryNode *>(old);
    const int n = int(m_strands.size());
    if (n == 0 || width() <= 0 || height() <= 0) {
        delete node;
        return nullptr;
    }
    if (!node) {
        node = new QSGGeometryNode;
        auto *g = new QSGGeometry(QSGGeometry::defaultAttributes_ColoredPoint2D(), 0, 0, QSGGeometry::UnsignedIntType);
        g->setDrawingMode(QSGGeometry::DrawTriangles);
        node->setGeometry(g);
        auto *material = new QSGVertexColorMaterial;
        material->setFlag(QSGMaterial::Blending);
        node->setMaterial(material);
        node->setFlags(QSGNode::OwnsGeometry | QSGNode::OwnsMaterial);
    }
    QSGGeometry *g = node->geometry();
    if (g->vertexCount() != n * kVertices)
        g->allocate(n * kVertices, n * kIndices);

    auto *v = g->vertexDataAsColoredPoint2D();
    auto *idx = g->indexDataAsUInt();
    const float w = float(width()), h = float(height());
    const float pad = 3;
    const float inner = h - 2 * pad;
    const float progress = float(m_progress);
    // thinner wires when there are many
    const float core = n > 100 ? 0.55f : n > 40 ? 0.8f : 1.2f;
    const float glow = n > 100 ? 1.3f : n > 40 ? 1.9f : 2.8f;

    for (int s = 0; s < n; ++s) {
        const SortTool::Strand &wire = m_strands[std::size_t(s)];
        QColor color(0x2d, 0xe2, 0xe6);
        if (wire.dropped)
            color = QColor(0xff, 0x4d, 0x6d);
        else if (wire.group >= 0 && !m_palette.isEmpty())
            color = m_palette[wire.group % m_palette.size()];
        else if (m_palette.size() >= 2) {
            // without groups the colour tells the old place, so crossings show
            const QColor &a = m_palette[0], &b = m_palette[1];
            const float t = wire.from;
            color = QColor::fromRgbF(float(a.redF() + (b.redF() - a.redF()) * t), float(a.greenF() + (b.greenF() - a.greenF()) * t),
                                     float(a.blueF() + (b.blueF() - a.blueF()) * t));
        }
        float strength = 0.62f;
        if (m_highlight >= 0)
            strength = wire.group == m_highlight ? 1.f : 0.1f;

        const float y0 = pad + wire.from * inner;
        const float y1 = pad + (wire.from + (wire.to - wire.from) * progress) * inner;
        const float slopeScale = (y1 - y0) / w;
        for (int i = 0; i <= kSteps; ++i) {
            const float t = float(i) / kSteps;
            const float x = t * w;
            const float y = y0 + (y1 - y0) * ease(t);
            const float slope = slopeScale * 6 * t * (1 - t);
            const float len = std::sqrt(1 + slope * slope);
            const float nx = -slope / len, ny = 1 / len;

            float a = strength;
            if (wire.dropped)
                a *= std::max(0.f, 1 - t * (0.4f + 1.6f * progress));
            float boost = 0;
            if (m_pulse >= 0) {
                // every wire is a little late or early, or it would look like a wall
                const float shift = std::fmod(float(s) * 0.618f, 1.f);
                float gap = std::fabs(t - std::fmod(float(m_pulse) + shift, 1.f));
                gap = std::min(gap, 1 - gap);
                boost = std::exp(-gap * gap * 900) * 0.9f;
            }
            a = std::min(1.f, a + boost * strength);
            const auto mix = [&](float c) { return uchar(255 * std::min(1.f, c + boost * 0.55f) * a); };
            const uchar r = mix(float(color.redF())), gr = mix(float(color.greenF())), b = mix(float(color.blueF())), al = uchar(255 * a);

            const int base = s * kVertices + i * kRails;
            const float off[kRails] = {-glow, -core, core, glow};
            for (int k = 0; k < kRails; ++k) {
                const bool edge = k == 0 || k == kRails - 1;
                v[base + k].set(x + nx * off[k], y + ny * off[k], edge ? 0 : r, edge ? 0 : gr, edge ? 0 : b, edge ? 0 : al);
            }
        }
        quint32 *to = idx + s * kIndices;
        const auto first = quint32(s * kVertices);
        for (int i = 0; i < kSteps; ++i) {
            for (int k = 0; k < kRails - 1; ++k) {
                const quint32 p = first + quint32(i * kRails + k);
                *to++ = p;
                *to++ = p + 1;
                *to++ = p + kRails;
                *to++ = p + 1;
                *to++ = p + kRails + 1;
                *to++ = p + kRails;
            }
        }
    }
    node->markDirty(QSGNode::DirtyGeometry);
    return node;
}
