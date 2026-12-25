// LoPHarp · CipherSort
#pragma once
#include "tools/ciphertool.h"

#include <QColor>
#include <QPointer>
#include <QQuickItem>
#include <vector>

// The fingerprint of the bytes: 16 by 16 cells, one for each byte value, the
// brighter the more often it occurs. Text lights up a few cells, good
// encryption lights all of them alike.
class BytePrint : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(CipherTool *source READ source WRITE setSource NOTIFY sourceChanged)
    Q_PROPERTY(qreal blend READ blend WRITE setBlend NOTIFY blendChanged) // 0 = previous print, 1 = current
    Q_PROPERTY(QColor low READ low WRITE setLow NOTIFY colorsChanged)
    Q_PROPERTY(QColor high READ high WRITE setHigh NOTIFY colorsChanged)
public:
    explicit BytePrint(QQuickItem *parent = nullptr);
    CipherTool *source() const { return m_source; }
    void setSource(CipherTool *source);
    qreal blend() const { return m_blend; }
    void setBlend(qreal v);
    QColor low() const { return m_low; }
    void setLow(const QColor &c);
    QColor high() const { return m_high; }
    void setHigh(const QColor &c);

signals:
    void sourceChanged();
    void blendChanged();
    void colorsChanged();
    void renewed();

protected:
    QSGNode *updatePaintNode(QSGNode *old, UpdatePaintNodeData *) override;

private:
    void take();
    QPointer<CipherTool> m_source;
    std::vector<float> m_from, m_to;
    qreal m_blend = 1;
    QColor m_low = QColor(0x15, 0x46, 0x3f), m_high = QColor(0x4d, 0xff, 0x8a);
};
