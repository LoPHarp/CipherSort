// LoPHarp · CipherSort
#pragma once
#include "tools/sorttool.h"

#include <QColor>
#include <QQuickItem>
#include <vector>

// The loom: a wire for each sampled line, from its place before the sort (left)
// to its place after (right). Wires of one group share a colour; removed copies
// fade out in red halfway.
class Loom : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(SortTool *source READ source WRITE setSource NOTIFY sourceChanged)
    Q_PROPERTY(qreal progress READ progress WRITE setProgress NOTIFY progressChanged) // 0 = straight, 1 = sorted
    Q_PROPERTY(qreal pulse READ pulse WRITE setPulse NOTIFY pulseChanged)             // 0..1, place of the running light
    Q_PROPERTY(QList<QColor> colors READ colors WRITE setColors NOTIFY colorsChanged)
    Q_PROPERTY(int demo READ demo WRITE setDemo NOTIFY sourceChanged) // this many made-up wires instead of a source
    Q_PROPERTY(QColor target READ target WRITE setTarget NOTIFY colorsChanged) // wires turn into this colour on the way
    Q_PROPERTY(int highlight READ highlight WRITE setHighlight NOTIFY highlightChanged) // a group, -1 for all
public:
    explicit Loom(QQuickItem *parent = nullptr);

    SortTool *source() const { return m_source; }
    void setSource(SortTool *source);
    qreal progress() const { return m_progress; }
    void setProgress(qreal v);
    qreal pulse() const { return m_pulse; }
    void setPulse(qreal v);
    QList<QColor> colors() const { return m_colors; }
    void setColors(const QList<QColor> &colors);
    int demo() const { return m_demo; }
    void setDemo(int wires);
    QColor target() const { return m_target; }
    void setTarget(const QColor &color);
    Q_INVOKABLE void shuffle(); // new made-up wires
    int highlight() const { return m_highlight; }
    void setHighlight(int group);

signals:
    void sourceChanged();
    void progressChanged();
    void pulseChanged();
    void colorsChanged();
    void highlightChanged();
    void rewired(); // new wires, a good moment to animate progress

protected:
    QSGNode *updatePaintNode(QSGNode *old, UpdatePaintNodeData *) override;
    void geometryChange(const QRectF &now, const QRectF &before) override;

private:
    void take();
    QPointer<SortTool> m_source;
    std::vector<SortTool::Strand> m_strands;
    qreal m_progress = 1;
    qreal m_pulse = -1;
    QList<QColor> m_colors;
    int m_highlight = -1;
    int m_demo = 0;
    QColor m_target;
};
