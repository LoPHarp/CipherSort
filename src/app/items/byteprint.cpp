// LoPHarp · CipherSort
#include "items/byteprint.h"

#include <QSGGeometryNode>
#include <QSGVertexColorMaterial>
#include <cmath>

BytePrint::BytePrint(QQuickItem *parent)
    : QQuickItem(parent)
    , m_from(256, 0.f)
    , m_to(256, 0.f)
{
    setFlag(ItemHasContents);
}

void BytePrint::setSource(CipherTool *source)
{
    if (source == m_source)
        return;
    if (m_source)
        disconnect(m_source, nullptr, this, nullptr);
    m_source = source;
    if (source)
        connect(source, &CipherTool::printChanged, this, &BytePrint::take);
    take();
    emit sourceChanged();
}

void BytePrint::take()
{
    if (!m_source || m_source->histogram() == m_to)
        return;
    for (std::size_t i = 0; i < 256; ++i)
        m_from[i] += (m_to[i] - m_from[i]) * float(m_blend);
    m_to = m_source->histogram();
    m_blend = 0;
    update();
    emit renewed();
}

void BytePrint::setBlend(qreal v)
{
    m_blend = v;
    update();
    emit blendChanged();
}

void BytePrint::setLow(const QColor &c)
{
    m_low = c;
    update();
    emit colorsChanged();
}

void BytePrint::setHigh(const QColor &c)
{
    m_high = c;
    update();
    emit colorsChanged();
}

QSGNode *BytePrint::updatePaintNode(QSGNode *old, UpdatePaintNodeData *)
{
    auto *node = static_cast<QSGGeometryNode *>(old);
    if (!node) {
        node = new QSGGeometryNode;
        auto *g = new QSGGeometry(QSGGeometry::defaultAttributes_ColoredPoint2D(), 256 * 6);
        g->setDrawingMode(QSGGeometry::DrawTriangles);
        node->setGeometry(g);
        auto *material = new QSGVertexColorMaterial;
        material->setFlag(QSGMaterial::Blending);
        node->setMaterial(material);
        node->setFlags(QSGNode::OwnsGeometry | QSGNode::OwnsMaterial);
    }
    auto *v = node->geometry()->vertexDataAsColoredPoint2D();
    const float cw = float(width()) / 16, ch = float(height()) / 16;
    const float gap = std::max(1.f, std::floor(std::min(cw, ch) * 0.14f));
    for (int i = 0; i < 256; ++i) {
        const auto k = std::size_t(i);
        // the root lifts rare bytes, otherwise only the space would show
        const float level = std::sqrt(m_from[k] + (m_to[k] - m_from[k]) * float(m_blend));
        const float a = 0.16f + 0.84f * level;
        const auto mix = [&](float lo, float hi) { return uchar(255 * (lo + (hi - lo) * level) * a); };
        const uchar r = mix(float(m_low.redF()), float(m_high.redF())), g = mix(float(m_low.greenF()), float(m_high.greenF())),
                    b = mix(float(m_low.blueF()), float(m_high.blueF())), al = uchar(255 * a);
        const float x0 = float(i % 16) * cw, y0 = float(i / 16) * ch;
        const float x1 = x0 + cw - gap, y1 = y0 + ch - gap;
        QSGGeometry::ColoredPoint2D *p = v + i * 6;
        p[0].set(x0, y0, r, g, b, al);
        p[1].set(x1, y0, r, g, b, al);
        p[2].set(x0, y1, r, g, b, al);
        p[3].set(x1, y0, r, g, b, al);
        p[4].set(x1, y1, r, g, b, al);
        p[5].set(x0, y1, r, g, b, al);
    }
    node->markDirty(QSGNode::DirtyGeometry);
    return node;
}
