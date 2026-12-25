// LoPHarp · CipherSort
#include "film.h"
#include "appcontroller.h"

#include <QFontMetricsF>
#include <QHash>
#include <QPainter>
#include <QPainterPath>
#include <QProcess>

namespace {
constexpr int Strip = 72; // under the window, for the words

const QHash<QString, QStringList> Words = {
    {"en", {"A folder of lists on the left, the tools on the right", "Links are all mixed up, some of them repeat", "You see where every line will go before anything changes",
            "The lines fly to their places, copies leave", "Any step can be taken back", "A long password and a strong cipher: Argon2id and XChaCha20-Poly1305",
            "The text turns into the real bytes of the file", "A wrong password opens nothing", "The right one brings every line back",
            "One line can be hidden, the rest stays readable", "Any files at once: photos, archives, tables", "Four languages, switched on the fly", "CipherSort 3"}},
    {"ru", {"Слева папка со списками, справа инструменты", "Ссылки вперемешку, часть повторяется", "Видно, куда переедет каждая строка, ещё до сортировки",
            "Строки разлетаются по местам, повторы уходят", "Любой шаг можно отменить", "Длинный пароль и стойкий шифр: Argon2id и XChaCha20-Poly1305",
            "Текст превращается в настоящие байты файла", "Чужой пароль ничего не откроет", "Верный возвращает каждую строку",
            "Можно спрятать отдельные строки, остальное читается", "Любые файлы пачкой: фото, архивы, таблицы", "Четыре языка, меняются на лету", "CipherSort 3"}},
    {"uk", {"Ліворуч тека зі списками, праворуч інструменти", "Посилання впереміш, частина повторюється", "Видно, куди переїде кожен рядок, ще до сортування",
            "Рядки розлітаються по місцях, повтори зникають", "Будь-який крок можна скасувати", "Довгий пароль і стійкий шифр: Argon2id та XChaCha20-Poly1305",
            "Текст перетворюється на справжні байти файлу", "Чужий пароль нічого не відкриє", "Правильний повертає кожен рядок",
            "Можна сховати окремі рядки, решта читається", "Будь-які файли разом: фото, архіви, таблиці", "Чотири мови, змінюються на льоту", "CipherSort 3"}},
    {"el", {"Αριστερά ο φάκελος με τις λίστες, δεξιά τα εργαλεία", "Ανακατεμένοι σύνδεσμοι, μερικοί επαναλαμβάνονται", "Φαίνεται πού θα πάει κάθε γραμμή πριν αλλάξει κάτι",
            "Οι γραμμές πετούν στη θέση τους, τα αντίγραφα φεύγουν", "Κάθε βήμα αναιρείται", "Μεγάλος κωδικός και ισχυρό κρυπτοσύστημα: Argon2id, XChaCha20-Poly1305",
            "Το κείμενο γίνεται τα πραγματικά byte του αρχείου", "Λάθος κωδικός δεν ανοίγει τίποτα", "Ο σωστός επαναφέρει κάθε γραμμή",
            "Κρύβονται μεμονωμένες γραμμές, οι άλλες διαβάζονται", "Πολλά αρχεία μαζί: φωτογραφίες, πίνακες", "Τέσσερις γλώσσες, αλλάζουν αμέσως", "CipherSort 3"}}};

const QColor Green("#4dff88"), Purple("#a86bff"), Cyan("#2de2e6"), Red("#ff4d6d"), Blue("#4d9fff");

// The window, the mouse and the words under them
class Camera
{
public:
    Camera(Stage &stage, const QString &file)
        : s(stage)
    {
        const QSize frame = s.w->grabWindow().size() + QSize(0, Strip);
        m_canvas = QImage(frame, QImage::Format_RGB888);
        m_ffmpeg.setProcessChannelMode(QProcess::ForwardedChannels);
        m_ffmpeg.start("ffmpeg", {"-y", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", QString("%1x%2").arg(frame.width()).arg(frame.height()),
                                  "-r", QString::number(s.fps), "-i", "-", "-c:v", "libx264", "-preset", "medium", "-crf", "17", "-pix_fmt", "yuv420p",
                                  "-movflags", "+faststart", file});
        m_ffmpeg.waitForStarted();
        s.film = [this](const QImage &picture) { shoot(picture); };
    }
    int finish()
    {
        s.film = nullptr;
        m_ffmpeg.closeWriteChannel();
        m_ffmpeg.waitForFinished(120000);
        return m_ffmpeg.exitCode();
    }
    void say(const QString &text, const QColor &color)
    {
        m_text = text;
        m_color = color;
        m_since = 0;
    }

private:
    void shoot(const QImage &picture)
    {
        QPainter p(&m_canvas);
        p.setRenderHint(QPainter::Antialiasing);
        const double scale = picture.devicePixelRatio();
        QImage flat = picture;
        flat.setDevicePixelRatio(1);
        p.drawImage(0, 0, flat);
        words(p, QRectF(0, flat.height(), flat.width(), Strip));
        pointer(p, scale);
        p.end();
        ++m_since;
        for (int y = 0; y < m_canvas.height(); ++y)
            m_ffmpeg.write(reinterpret_cast<const char *>(m_canvas.constScanLine(y)), qint64(m_canvas.width()) * 3);
        while (m_ffmpeg.bytesToWrite() > 30'000'000 && m_ffmpeg.waitForBytesWritten()) { }
    }
    // The letters settle from left to right, like the title of the program does
    void words(QPainter &p, const QRectF &area)
    {
        p.fillRect(area, QColor("#030807"));
        p.fillRect(QRectF(area.topLeft(), QSizeF(area.width(), 2)), QColor(m_color.red(), m_color.green(), m_color.blue(), 90));
        const double seconds = double(m_since) / s.fps;
        const int ready = int(seconds * 90);
        QString text = m_text.left(ready);
        static const QString noise = "#/<>=+*%01";
        for (int i = ready; i < std::min<int>(ready + 3, int(m_text.size())); ++i)
            text += noise[(i * 7 + m_since * 3) % noise.size()];
        QFont font("Tektur");
        font.setPixelSize(32);
        font.setWeight(QFont::Medium);
        p.setFont(font);
        const double x = (area.width() - QFontMetricsF(font).horizontalAdvance(m_text)) / 2;
        p.setPen(m_color);
        p.drawText(QRectF(x, area.y(), area.width() - x, area.height()), Qt::AlignVCenter | Qt::AlignLeft, text);
    }
    void pointer(QPainter &p, double scale)
    {
        const QPointF at = s.mouse * scale;
        if (s.press > 0) {
            QColor ring = m_color;
            ring.setAlphaF(float(s.press));
            p.setPen(QPen(ring, 3));
            p.setBrush(Qt::NoBrush);
            const double r = 10 + 34 * (1 - s.press);
            p.drawEllipse(at, r, r);
        }
        QPainterPath arrow;
        arrow.moveTo(0, 0);
        for (const QPointF &c : {QPointF(0, 17), QPointF(4.2, 13.2), QPointF(7, 19.4), QPointF(9.8, 18.2), QPointF(7.1, 12.2), QPointF(12.6, 12)})
            arrow.lineTo(c);
        arrow.closeSubpath();
        p.save();
        p.translate(at);
        p.scale(scale * 1.25, scale * 1.25);
        p.setPen(QPen(QColor("#02100a"), 1.4));
        p.setBrush(Qt::white);
        p.drawPath(arrow);
        p.restore();
    }

    Stage &s;
    QImage m_canvas;
    QProcess m_ffmpeg;
    QString m_text;
    QColor m_color = Green;
    int m_since = 0;
};
}

int film(Stage &s, AppController &app, const Translator &t, const QString &language, const QString &folder, const Samples &names)
{
    const auto idle = [&] { return !app.current() || !app.current()->isBusy(); };
    const auto line = [&](int row) {
        QQuickItem *list = s.kind("LineView");
        return list->mapToScene({330, (row + 0.5) * list->property("rowHeight").toDouble() - list->property("contentY").toDouble()});
    };
    const auto password = [&](const QString &text) { s.type(text, 40); };
    const QStringList say = Words.value(language, Words["en"]);
    const QString secret = "orbit-velvet-canyon-mango-88";

    app.files()->setRoot(folder);
    s.mouse = {720, 640};
    s.wait(600);
    Camera camera(s, s.out + "/film-" + language + ".mp4");

    // the start page, then the folder
    camera.say(say[12], Green);
    s.wait(2200);
    camera.say(say[0], Green);
    s.wait(1700);

    camera.say(say[1], Green);
    s.click(names.bookmarks);
    s.wait(1900);

    camera.say(say[2], Cyan);
    s.click(t.t("presetSites"));
    s.wait(2200);
    s.moveTo(line(1));
    s.moveTo(line(9), 1100);
    s.wait(500);

    camera.say(say[3], Cyan);
    s.click(s.button(t.t("sortApply")));
    s.wait(3400);

    camera.say(say[4], Cyan);
    s.click(t.t("toolHistory"));
    s.wait(700);
    s.key(Qt::Key_Z, Qt::ControlModifier);
    s.wait(1300);
    s.key(Qt::Key_Y, Qt::ControlModifier);
    s.wait(1500);

    camera.say(say[5], Purple);
    s.click(t.t("toolProtect"));
    s.wait(700);
    s.click(s.kind("SecretField"));
    password(secret);
    s.key(Qt::Key_Return);
    password(secret);
    s.wait(900);

    s.click(t.t("encrypt"));
    s.until(idle);
    camera.say(say[6], Purple);
    s.wait(3600);

    camera.say(say[7], Red);
    s.moveTo({640, 560});
    password("12345678");
    s.key(Qt::Key_Return);
    s.until(idle);
    s.wait(2000);

    password(secret); // the wrong one is selected, typing replaces it
    s.key(Qt::Key_Return);
    s.until(idle);
    camera.say(say[8], Green);
    s.wait(3000);

    camera.say(say[9], Purple);
    s.click(names.codes);
    s.wait(400);
    s.click(names.backup);
    s.wait(800);
    s.click(line(2));
    s.click(line(4), Qt::ShiftModifier);
    s.wait(500);
    s.click(s.find([](QQuickItem *i) { return i->objectName() == "linePassword"; }));
    password("made-up");
    s.wait(300);
    s.click(t.t("hideLines", app.current()->model()->selectedCount()));
    s.until(idle);
    s.wait(2200);
    s.settle(600); // the counts are made a moment later
    if (app.property("stats").toMap().value("hidden").toInt() == 0) {
        qWarning("The lines were not hidden");
        camera.finish();
        return 1;
    }

    camera.say(say[10], Purple);
    s.click(t.t("toolBatch"));
    s.wait(500);
    app.batch()->addUrls({app.toUrl(folder + '/' + names.spending), app.toUrl(folder + '/' + names.games), app.toUrl(folder + '/' + names.week), app.toUrl(folder + '/' + names.codes + '/' + names.guest)});
    s.wait(1000);
    s.click(s.kind("SecretField"));
    password(secret);
    s.key(Qt::Key_Return);
    password(secret);
    s.wait(400);
    s.click(t.t("batchEncrypt", 4));
    s.until([&] { return !app.batch()->property("running").toBool(); });
    s.wait(1700);

    camera.say(say[11], Green);
    s.click(t.t("toolSettings"));
    s.wait(600);
    // round the four of them, back to the one it began with
    const QStringList codes = {"ru", "uk", "en", "el"}, languages = {"Русский", "Українська", "English", "Ελληνικά"};
    for (int i = 1; i <= languages.size(); ++i) {
        s.click(languages[(codes.indexOf(language) + i) % languages.size()]);
        s.wait(850);
    }
    // and everything goes back under the lock
    app.setCurrentIndex(0);
    s.click(t.t("toolProtect"));
    s.wait(700);
    camera.say(say[12], Purple);
    s.click(t.t("lockNow"));
    s.until(idle);
    s.wait(3600);
    return camera.finish();
}
