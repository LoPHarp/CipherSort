// LoPHarp · CipherSort
#pragma once
#include <QAbstractItemModel>
#include <QAnimationDriver>
#include <QDir>
#include <QElapsedTimer>
#include <QGuiApplication>
#include <QImage>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTest>
#include <functional>

// Time that moves one film frame at a time, however slow drawing is
class FilmClock : public QAnimationDriver
{
public:
    void step(int ms) { m_now += ms; advance(); }
    void advance() override { advanceAnimation(); }
    // Qt counts from the last start, and it stops the clock whenever nothing moves
    qint64 elapsed() const override { return m_now - m_started; }

protected:
    void start() override
    {
        m_started = m_now;
        QAnimationDriver::start();
    }

private:
    qint64 m_now = 0, m_started = 0;
};

// Finds things on the screen by what is written on them, clicks and types
class Stage
{
public:
    Stage(QQuickWindow *window, const QString &folder)
        : w(window)
        , out(folder)
    {
    }

    QQuickWindow *w;
    QString out;
    FilmClock clock;
    int fps = 30;
    qint64 frames = 0;
    std::function<void(const QImage &)> film;
    QPointF mouse{400, 400};
    double press = 0; // fades after a click

    static bool shown(QQuickItem *i)
    {
        for (; i; i = i->parentItem())
            if (!i->isVisible() || i->opacity() == 0)
                return false;
        return true;
    }
    QQuickItem *find(const std::function<bool(QQuickItem *)> &fits, QQuickItem *in = nullptr) const
    {
        QQuickItem *root = in ? in : w->contentItem();
        for (QQuickItem *child : root->childItems()) {
            if (fits(child) && shown(child))
                return child;
            if (QQuickItem *deep = find(fits, child))
                return deep;
        }
        return nullptr;
    }
    QQuickItem *words(const QString &text) const
    {
        QQuickItem *item = find([&](QQuickItem *i) { return i->property("text").toString() == text && i->width() > 0; });
        if (!item)
            qWarning("Nothing says \"%s\"", qPrintable(text));
        return item;
    }
    QQuickItem *kind(const char *type) const
    {
        return find([&](QQuickItem *i) { return QByteArray(i->metaObject()->className()).startsWith(type); });
    }
    // a title may say the same as the button under it
    QQuickItem *button(const QString &text) const
    {
        return find([&](QQuickItem *i) { return QByteArray(i->metaObject()->className()).startsWith("NeonButton") && i->property("text").toString() == text; });
    }
    QPointF centre(QQuickItem *i) const { return i ? i->mapToScene({i->width() / 2, i->height() / 2}) : mouse; }

    void frame()
    {
        ++frames;
        clock.step(int(frames * 1000 / fps - (frames - 1) * 1000 / fps));
        press = std::max(0.0, press - 2.6 / fps);
        QCoreApplication::processEvents(QEventLoop::AllEvents, 5);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        if (film)
            film(w->grabWindow());
        else
            QThread::msleep(2);
    }
    void wait(int ms)
    {
        for (int i = 0; i < ms * fps / 1000; ++i)
            frame();
    }
    // lets short real timers (search, preview) run out
    void settle(int ms = 220)
    {
        const auto was = std::move(film);
        film = nullptr;
        QTest::qWait(ms);
        film = was;
    }
    // real work in the background, not an animation
    void until(const std::function<bool()> &ready, int limit = 20000)
    {
        QElapsedTimer t;
        t.start();
        const auto was = film;
        for (int n = 0; !ready() && t.elapsed() < limit; ++n) {
            if (n > fps * 7 / 10)
                film = nullptr; // nobody wants to watch the waiting
            frame();
            QThread::msleep(5);
        }
        film = was;
    }
    void moveTo(const QPointF &to, int ms = 450)
    {
        const QPointF from = mouse;
        const int n = film ? std::max(1, ms * fps / 1000) : 1;
        for (int i = 1; i <= n; ++i) {
            const double t = double(i) / n, e = t * t * (3 - 2 * t);
            mouse = from + (to - from) * e;
            QTest::mouseMove(w, mouse.toPoint());
            frame();
        }
    }
    void click(const QPointF &at, Qt::KeyboardModifiers mods = {}, Qt::MouseButton button = Qt::LeftButton)
    {
        moveTo(at);
        press = 1;
        QTest::mouseClick(w, button, mods, at.toPoint());
        frame();
    }
    // rolls the panel until the item is in sight
    void reveal(QQuickItem *i)
    {
        QQuickItem *panel = i ? i->parentItem() : nullptr;
        while (panel && !panel->inherits("QQuickFlickable"))
            panel = panel->parentItem();
        if (!panel)
            return;
        const double top = i->mapToItem(panel, {0, 0}).y(), low = top + i->height() + 14 - panel->height();
        const double way = low > 0 ? low : std::min(0.0, top - 14), from = panel->property("contentY").toDouble();
        const int n = way == 0 ? 0 : film ? fps * 4 / 10 : 1;
        for (int k = 1; k <= n; ++k) {
            const double t = double(k) / n;
            panel->setProperty("contentY", from + way * t * t * (3 - 2 * t));
            frame();
        }
    }
    void click(QQuickItem *i)
    {
        reveal(i);
        click(centre(i));
    }
    void click(const QString &text) { click(words(text)); }
    void type(const QString &text, int ms = 45)
    {
        for (const QChar c : text) {
            QObject *focus = w->focusObject();
            QKeyEvent down(QEvent::KeyPress, 0, Qt::NoModifier, QString(c)), up(QEvent::KeyRelease, 0, Qt::NoModifier, QString(c));
            if (focus) {
                QCoreApplication::sendEvent(focus, &down);
                QCoreApplication::sendEvent(focus, &up);
            }
            if (film)
                wait(ms);
        }
        frame();
    }
    void key(Qt::Key k, Qt::KeyboardModifiers mods = {})
    {
        QTest::keyClick(w, k, mods);
        frame();
    }
    void shot(const QString &name)
    {
        const auto was = std::move(film);
        film = nullptr;
        wait(60);
        w->grabWindow().save(out + '/' + name + ".png");
        film = was;
    }
};
