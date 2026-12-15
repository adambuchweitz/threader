#include <QPainter>
#include <QDir>
#include <QClipboard>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalServer>
#include <QLocalSocket>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QtTest>

#include "backend.h"
#include "theme.h"
#include "translator.h"

namespace {

bool write(const QString &path, const QByteArray &contents) {
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(contents) == contents.size();
}

int lines(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll().count('\n') : 0;
}

// The window's item with this objectName. What a Repeater, ListView or Loader
// makes isn't a QObject child of the window, so findChild never finds it; walk
// the items instead. Popups aren't items: find those with findChild.
QQuickItem *item(QQuickItem *from, const QString &name) {
    for (auto *child : from->childItems()) {
        if (child->objectName() == name)
            return child;
        if (auto *found = item(child, name))
            return found;
    }
    return nullptr;
}

// A hyprctl that answers with response.json beside it and counts its calls.
QString fakeHyprctl(const QString &directory) {
    const QString command = directory + "/hyprctl";
    write(command, "#!/bin/bash\necho >> '" + directory.toUtf8() + "/calls'\ncat '" + directory.toUtf8()
                       + "/response.json'\n");
    QFile::setPermissions(command, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    return command;
}

QJsonObject readCatalog(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()).object() : QJsonObject();
}

// The placeholders in a text, sorted: %1 to %99, and the count (%n, %Ln).
QStringList placeholders(const QString &text) {
    static const QRegularExpression placeholder("%L?(?:[1-9][0-9]?|n)");
    QStringList found;
    for (auto it = placeholder.globalMatch(text); it.hasNext();)
        found << it.next().captured();
    found.sort();
    return found;
}

// Every text the sources hand to qsTr() or tr(), and whether a call passes it
// a count. It walks the code a token at a time, so a string never hides a
// comment or the other way round, C++'s adjacent literals join, and QML's
// single quotes count. A text that isn't a literal can't be in a catalog.
QMap<QString, bool> translatables(const QString &folder, QStringList *problems) {
    QMap<QString, bool> found;
    for (const QFileInfo &info : QDir(folder).entryInfoList({"*.qml", "*.js", "*.cpp", "*.h"}, QDir::Files)) {
        QFile file(info.filePath());
        if (!file.open(QIODevice::ReadOnly))
            continue;
        const QString code = QString::fromUtf8(file.readAll());
        qsizetype i = 0;
        auto literal = [&](QString *text) {
            const QChar quote = code[i++];
            for (; i < code.size() && code[i] != quote; ++i) {
                if (code[i] == '\\' && i + 1 < code.size()) {
                    const QChar escaped = code[++i];
                    const int digits = escaped == 'u' ? 4 : escaped == 'x' ? 2 : 0;
                    bool hex = false;
                    const ushort unit = code.mid(i + 1, digits).toUShort(&hex, 16);
                    if (digits && hex) {
                        *text += QChar(unit);
                        i += digits;
                    } else {
                        *text += escaped == 'n' ? QChar('\n') : escaped == 't' ? QChar('\t') : escaped;
                    }
                } else {
                    *text += code[i];
                }
            }
            ++i;
        };
        auto skipSpace = [&] {
            while (i < code.size() && code[i].isSpace())
                ++i;
        };
        while (i < code.size()) {
            const QChar c = code[i];
            if (code.mid(i, 2) == "//") {
                i = code.indexOf('\n', i);
                if (i < 0)
                    break;
            } else if (code.mid(i, 2) == "/*") {
                i = code.indexOf("*/", i + 2);
                if (i < 0)
                    break;
                i += 2;
            } else if (c == '"' || c == '\'') {
                QString skipped;
                literal(&skipped);
            } else if (c.isLetter() || c == '_') {
                const qsizetype start = i;
                while (i < code.size() && (code[i].isLetterOrNumber() || code[i] == '_'))
                    ++i;
                const QString word = code.mid(start, i - start);
                skipSpace();
                if ((word != "qsTr" && word != "tr") || i >= code.size() || code[i] != '(')
                    continue;
                ++i;
                skipSpace();
                if (i >= code.size() || (code[i] != '"' && code[i] != '\'')) {
                    *problems << info.fileName() + ": not a literal: " + code.mid(start, 40);
                    continue;
                }
                QString text;
                do {
                    literal(&text);
                    skipSpace();
                } while (i < code.size() && code[i] == '"');
                // The arguments after the text, to the call's closing parenthesis.
                int depth = 0, commas = 0;
                while (i < code.size()) {
                    const QChar d = code[i];
                    if (d == '"' || d == '\'') {
                        QString skipped;
                        literal(&skipped);
                        continue;
                    }
                    if (d == '(' || d == '[' || d == '{')
                        ++depth;
                    else if ((d == ')' || d == ']' || d == '}') && depth-- == 0)
                        break;
                    else if (d == ',' && depth == 0)
                        ++commas;
                    ++i;
                }
                found[text] = found.value(text) || commas >= 2;
            } else {
                ++i;
            }
        }
    }
    return found;
}

} // namespace

class ThreaderTests : public QObject {
    Q_OBJECT

private slots:
    void initTestCase() {
        QQuickStyle::setStyle("Material");
        qmlRegisterType<ThreadSlice>("Threader", 1, 0, "ThreadSlice");
    }

    void stackKeepsPixelsAndOrder() {
        QTemporaryDir dir;
        QList<QUrl> urls;
        for (int i = 0; i < 12; ++i) {
            QImage image(10 + 2*i, 5, QImage::Format_RGB32);
            image.fill(QColor(i, 0, 0));
            QFile file(dir.filePath(QString::number(i) + ".png"));
            QVERIFY(file.open(QIODevice::WriteOnly));
            QVERIFY(image.save(&file, "PNG"));
            QVERIFY(file.setFileTime(QDateTime::fromSecsSinceEpoch(1000000+i), QFile::FileModificationTime));
            urls << QUrl::fromLocalFile(file.fileName());
        }
        Backend backend(dir.path());
        QCOMPARE(backend.recent().size(), 10);
        QCOMPARE(backend.recent().first().toMap()["url"].toUrl(), urls.last());
        auto result = compose({urls[4], urls[2], urls[3]}, false);
        QCOMPARE(result.image.size(), QSize(122,263));
        QCOMPARE(result.image.pixelColor(52,52), QColor(4,0,0));
        QCOMPARE(result.image.pixelColor(52,129), QColor(2,0,0));
        QCOMPARE(result.image.pixelColor(52,206), QColor(3,0,0));
        QVERIFY(QFile::remove(urls[2].toLocalFile()));
        QVERIFY(!compose({urls[4], urls[2]}, true).error.isEmpty());
    }

    void cropKeepsTextAligned() {
        QTemporaryDir dir;
        for (bool dark : {false,true}) {
            const QColor paper = dark ? Qt::black : Qt::white;
            const QColor ink = dark ? Qt::white : Qt::black;
            QImage a(140,80,QImage::Format_RGB32);
            a.fill(paper);
            QPainter painter(&a);
            painter.fillRect(17,20,70,12,ink);
            painter.end();
            QImage b(100,60,QImage::Format_RGB32);
            b.fill(dark ? QColor(3,3,3) : QColor(252,252,252));
            b.setPixelColor(9,0,ink);
            b.setPixelColor(39,7,dark ? QColor(15,15,15) : QColor(240,240,240));
            QVERIFY(a.save(dir.filePath("a.png")));
            QVERIFY(b.save(dir.filePath("b.png")));
            QList<QUrl> urls{QUrl::fromLocalFile(dir.filePath("a.png")),
                             QUrl::fromLocalFile(dir.filePath("b.png"))};
            auto result = compose(urls,true);
            QCOMPARE(result.image.size(), QSize(174,196));
            QCOMPARE(result.rows.size(), 2);
            for (auto rect : result.rows) QCOMPARE(rect.width(),110);
            QCOMPARE(result.image.pixelColor(51,52),paper);
            QCOMPARE(result.image.pixelColor(52,52),ink);
            QCOMPARE(result.image.pixelColor(121,63),ink);
            QCOMPARE(result.image.pixelColor(52,136),ink);
            QCOMPARE(result.image.pixelColor(53,137),paper);
            QCOMPARE(result.image.pixelColor(82,143),b.pixelColor(39,7));
            QCOMPARE(result.rows[1].top()-result.rows[0].bottom()-1,32);
            QCOMPARE(result.image.pixelColor(0,0), QColor("#eef3f9"));
            QCOMPARE(result.image.pixelColor(87,32),paper);
            const QColor canvas("#eef3f9");
            for (const auto &card : result.rows) {
                QCOMPARE(card.left(),32);
                QCOMPARE(result.image.width()-card.right()-1,32);
                QCOMPARE(result.image.pixelColor(0,card.center().y()), canvas);
                QVERIFY(result.image.pixelColor(card.left()-2,card.center().y()).lightness() < canvas.lightness());
                QVERIFY(result.image.pixelColor(card.right()+2,card.center().y()).lightness() < canvas.lightness());
                QVERIFY(result.image.pixelColor(card.left()+25,card.bottom()+3).lightness() < canvas.lightness());
            }
            QCOMPARE(result.rows.first().top(),32);
            QCOMPARE(result.image.height()-result.rows.last().bottom()-1,32);
            QCOMPARE(result.image.pixelColor(87,result.image.height()-1),canvas);
            for (int y = 84; y < 116; ++y) {
                QCOMPARE(result.image.pixelColor(87,y),QColor("#344260"));
                QCOMPARE(result.image.pixelColor(10,y),QColor("#eef3f9"));
            }
            QCOMPARE(compose(urls,false).image.size(), QSize(244,316));
        }
    }

    void onlyMergeMatchingRows() {
        QTemporaryDir dir;
        QImage scene(120,120,QImage::Format_RGB32);
        scene.fill(Qt::white);
        for (int start : {10,50,90})
            for (int y = start; y < start+16; ++y)
                for (int x = 10; x < 40+y%9; ++x)
                    scene.setPixelColor(x,y,QColor(y,30,20));
        QList<QUrl> urls;
        for (int i = 0; i < 2; ++i) {
            auto path = dir.filePath(QString::number(i)+".png");
            QVERIFY(scene.copy(0,i*40,120,80).save(path));
            urls << QUrl::fromLocalFile(path);
            QCOMPARE(countLines(urls.last()),2);
        }
        QCOMPARE(compose(urls,true,false).image.height(),288);
        const auto merged = compose(urls,true,true);
        QCOMPARE(merged.image.height(),248);
        QCOMPARE(merged.image.pixelColor(52,180),QColor(90,30,20));
        std::reverse(urls.begin(),urls.end());
        QCOMPARE(compose(urls,true,true).image.height(),288);
    }

    void themeFallsBack() {
        QTemporaryDir dir;
        Theme theme(dir.path());
        QVERIFY(!theme.available());
        QCOMPARE(theme.accent(), QColor("#FFD60A"));
        QCOMPARE(theme.accentForeground(), QColor("black"));
        QVERIFY(!theme.light());
        QCOMPARE(theme.radius(), 0);
    }

    void themeReadsThePalette() {
        QTemporaryDir dir;
        QVERIFY(QDir(dir.path()).mkpath("theme"));
        QVERIFY(write(dir.path() + "/theme/colors.toml", "mode = \"light\"\n"
                                                         "theme_type = \"dark\"\n"
                                                         "accent = \"#112233\"\n"
                                                         "bg = #fafafa # paper\n"
                                                         "foreground = '#202020'\n"
                                                         "color1 = \"#aa0000\"\n"));

        Theme theme(dir.path());
        QVERIFY(theme.available());
        QCOMPARE(theme.accent(), QColor("#112233"));
        QCOMPARE(theme.accentForeground(), QColor("white"));
        QCOMPARE(theme.background(), QColor("#fafafa"));
        QCOMPARE(theme.foreground(), QColor("#202020"));
        QCOMPARE(theme.colors().value("red").value<QColor>(), QColor("#aa0000"));
        QVERIFY(theme.light());
    }

#ifdef Q_OS_LINUX
    void themeAsksHyprlandAgainOnlyWhenItReloads() {
        // The fake Hyprland lives outside the theme directory, whose changes
        // the Theme also follows.
        QTemporaryDir dir, hypr;
        const QString command = fakeHyprctl(hypr.path());
        QVERIFY(write(hypr.filePath("response.json"), "{\"int\":4}"));
        QLocalServer events;
        QVERIFY(events.listen(hypr.filePath("events.sock")));

        // Once on start, and once more when the event socket connects.
        Theme theme(dir.path(), nullptr, command, events.fullServerName());
        QTRY_VERIFY(events.hasPendingConnections());
        QLocalSocket *hyprland = events.nextPendingConnection();
        QTRY_COMPARE(lines(hypr.filePath("calls")), 2);
        QTRY_COMPARE(theme.radius(), 4);

        QVERIFY(write(hypr.filePath("response.json"), "{\"int\":10}"));
        QTest::qWait(300);
        QCOMPARE(lines(hypr.filePath("calls")), 2);
        // Events arrive in pieces; only a whole configreloaded line counts.
        hyprland->write("activewindow>>kitty,~\nconfigrel");
        hyprland->flush();
        QTest::qWait(100);
        QCOMPARE(lines(hypr.filePath("calls")), 2);
        hyprland->write("oaded>>\n");
        QTRY_COMPARE(theme.radius(), 10);
        QCOMPARE(lines(hypr.filePath("calls")), 3);
    }

    void themeReachesHyprlandOnceItListens() {
        QTemporaryDir dir, hypr;
        const QString command = fakeHyprctl(hypr.path());
        QVERIFY(write(hypr.filePath("response.json"), "{\"int\":4}"));
        Theme theme(dir.path(), nullptr, command, hypr.filePath("events.sock"));
        QTRY_COMPARE(theme.radius(), 4);

        QVERIFY(write(hypr.filePath("response.json"), "{\"int\":8}"));
        QLocalServer events;
        QVERIFY(events.listen(hypr.filePath("events.sock")));
        QTRY_VERIFY_WITH_TIMEOUT(events.hasPendingConnections(), 5000);
        QTRY_COMPARE(theme.radius(), 8);
    }

#endif

    void translatorFallsBackToEnglish() {
        QTemporaryDir dir;
        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("en"));
        QVERIFY(translator.translate("Main", "Save").isNull());
    }

    void translatorFollowsTheLanguageFile() {
        QTemporaryDir dir;
        QVERIFY(write(dir.path() + "/language", "pt-BR\n"));
        QVERIFY(write(dir.path() + "/pt.json", R"({"Save": "Guardar", "Open": "Abrir"})"));
        QVERIFY(write(dir.path() + "/pt-BR.json", R"({"Save": "Salvar"})"));

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("pt-BR"));
        QCOMPARE(translator.translate("Main", "Save"), QString("Salvar"));
        QCOMPARE(translator.translate("Main", "Open"), QString("Abrir"));
        QVERIFY(translator.translate("Main", "Quit").isNull());
    }

    void translatorSeesAFirstPick() {
        // Before the first pick there is no ~/.config/omarchy to watch.
        QTemporaryDir dir;
        QVERIFY(write(dir.path() + "/da.json", R"({"Save": "Gem"})"));
        Translator translator(dir.path() + "/omarchy/language", dir.path());
        QVERIFY(QDir(dir.path()).mkpath("omarchy"));
        QVERIFY(write(dir.path() + "/omarchy/language", "da\n"));
        QTRY_COMPARE(translator.translate("Main", "Save"), QString("Gem"));
    }

    void translatorPicksPluralForms() {
        QTemporaryDir dir;
        QVERIFY(write(dir.path() + "/language", "ru\n"));
        QVERIFY(write(dir.path() + "/en.json", R"({"%n clips": {"one": "%n clip", "other": "%n clips"},
                                                   "%n files": {"one": "%n file", "other": "%n files"}})"));
        QVERIFY(write(dir.path() + "/ru.json", R"({"%n clips": {"one": "%n клип", "few": "%n клипа", "many": "%n клипов", "other": "%n клипа"}})"));

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 21), QString("%n клип"));
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 22), QString("%n клипа"));
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 25), QString("%n клипов"));
        // An untranslated counted string falls back to English, with English rules.
        QCOMPARE(translator.translate("Main", "%n files", nullptr, 21), QString("%n files"));
    }

    void englishCatalogListsEveryString() {
        // en.json is what translators work from: every text the sources
        // translate is in it, as itself or, when counted, as its English
        // plural forms, and nothing else is.
        const QString sources = QFileInfo(QFINDTESTDATA("../src/Main.qml")).absolutePath();
        QStringList problems;
        const QMap<QString, bool> used = translatables(sources, &problems);
        const QJsonObject english = readCatalog(sources + "/i18n/en.json");
        for (auto it = used.begin(); it != used.end(); ++it) {
            const QJsonValue value = english.value(it.key());
            if (value.isUndefined())
                problems << "missing from en.json: " + it.key();
            else if (it.value() && (value.toObject().keys() != QStringList{"one", "other"}
                                    || value.toObject().value("other").toString() != it.key()))
                problems << "counted, so needs its one and other forms: " + it.key();
            else if (!it.value() && value.toString() != it.key())
                problems << "should be itself: " + it.key();
        }
        for (const QString &key : english.keys())
            if (!used.contains(key))
                problems << "in en.json but no source translates it: " + key;
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join('\n')));
    }

    void catalogsMatchTheEnglishOne() {
        // A catalog may lack a string (it shows in English meanwhile), but what
        // it has translates something in en.json, with the same placeholders,
        // and a counted string has every form its language uses.
        const QString folder = QFileInfo(QFINDTESTDATA("../src/i18n/en.json")).absolutePath();
        const QJsonObject english = readCatalog(folder + "/en.json");
        QStringList problems;
        for (const QFileInfo &file : QDir(folder).entryInfoList({"*.json"}, QDir::Files)) {
            const QString code = file.completeBaseName();
            const QJsonObject catalog = readCatalog(file.filePath());
            if (catalog.isEmpty())
                problems << code + ": not a JSON object, or empty";
            // Some languages reach a form only at a million ("many" in French).
            QSet<QString> categories{"other", Translator::pluralCategory(code, 1000000)};
            for (long long n = 0; n <= 1000; ++n)
                categories << Translator::pluralCategory(code, n);
            for (auto it = catalog.begin(); it != catalog.end(); ++it) {
                const QString where = code + ": " + it.key() + ": ";
                const QJsonValue source = english.value(it.key());
                if (source.isUndefined()) {
                    problems << where + "not in en.json";
                } else if (source.isString()) {
                    if (!it.value().isString() || it.value().toString().isEmpty())
                        problems << where + "needs a translation";
                    else if (placeholders(it.value().toString()) != placeholders(it.key()))
                        problems << where + "has other placeholders than the English";
                } else {
                    const QJsonObject forms = it.value().toObject();
                    const QStringList wanted = placeholders(source.toObject().value("other").toString());
                    for (const QString &category : categories)
                        if (forms.value(category).toString().isEmpty())
                            problems << where + "needs its " + category + " form";
                    // A form other than "other" may say its number in words.
                    for (auto form = forms.begin(); form != forms.end(); ++form) {
                        const QStringList has = placeholders(form.value().toString());
                        QStringList needed = wanted;
                        if (form.key() != "other")
                            needed.removeIf([&](const QString &p) { return p.endsWith('n') && !has.contains(p); });
                        if (has != needed)
                            problems << where + form.key() + " has other placeholders than the English";
                    }
                }
            }
        }
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join('\n')));
    }

    void windowLoadsAndAnswersTheKeyboard() {
        // A temp language and theme, so the test never depends on the desktop's.
        QTemporaryDir dir;
        Translator translator(dir.path() + "/language");
        QCoreApplication::installTranslator(&translator);
        Theme theme(dir.path());
        QImage shot(200, 100, QImage::Format_RGB32);
        shot.fill(Qt::blue);
        QVERIFY(shot.save(dir.filePath("example.png")));
        Backend backend(dir.path());

        QQmlApplicationEngine engine;
        QStringList warnings;
        connect(&engine, &QQmlEngine::warnings, this, [&](const QList<QQmlError> &errors) {
            for (const auto &error : errors)
                warnings << error.toString();
        });
        engine.rootContext()->setContextProperty("translator", &translator);
        engine.rootContext()->setContextProperty("theme", &theme);
        engine.rootContext()->setContextProperty("backend", &backend);
        engine.load(QUrl("qrc:/Main.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));

        QCOMPARE(window->color(), QColor("#ffffff"));
        QCOMPARE(window->property("accent").value<QColor>(), QColor("#1962f6"));
        QCOMPARE(window->property("accentText").value<QColor>(), QColor(Qt::white));
#ifdef Q_OS_LINUX
        QVERIFY(QDir(dir.path()).mkpath("theme"));
        const auto palette = dir.filePath("theme/colors.toml");
        QVERIFY(write(palette, "background=#0a1210\nforeground=#b5c9b8\naccent=#43d68c\n"));
        QTRY_COMPARE(window->color(), QColor("#0a1210"));
        QCOMPARE(window->property("accent").value<QColor>(), QColor("#43d68c"));
        QCOMPARE(window->property("accentText").value<QColor>(), QColor(Qt::black));
        QVERIFY(write(palette, "background=#fafafa\nforeground=#202020\naccent=#112233\n"));
        QTRY_COMPARE(window->color(), QColor("#fafafa"));
        QCOMPARE(window->property("accentText").value<QColor>(), QColor(Qt::white));
        QVERIFY(QFile::remove(palette));
        QTRY_COMPARE(window->color(), QColor("#ffffff"));
#endif
        auto *tile = item(window->contentItem(), "shot0");
        QVERIFY(tile);
        const QPoint center = tile->mapToScene(tile->boundingRect().center()).toPoint();
        QTest::mousePress(window, Qt::RightButton, {}, center);
        QVERIFY(!window->property("inspecting").toUrl().isEmpty());
        QTest::mouseRelease(window, Qt::RightButton, {}, center);
        QVERIFY(window->property("inspecting").toUrl().isEmpty());
        QTest::mouseClick(window, Qt::LeftButton, {}, center);
        QTRY_COMPARE(window->property("totalHeight").toInt(), 204);
        QTest::keyClick(window, Qt::Key_Z, Qt::ControlModifier);
        QCOMPARE(window->property("totalHeight").toInt(), 0);
        QTest::keyClick(window, Qt::Key_Z, Qt::ControlModifier | Qt::ShiftModifier);
        QTRY_COMPARE(window->property("totalHeight").toInt(), 204);
        QSignalSpy done(&backend, &Backend::message);
        QTest::keyClick(window, Qt::Key_C, Qt::ControlModifier);
        QTRY_COMPARE(done.size(), 1);
        QCOMPARE(QGuiApplication::clipboard()->image().pixelColor(52,52), QColor(Qt::blue));

        shot.fill(Qt::red);
        QVERIFY(shot.save(dir.filePath("second.png")));
        backend.refresh();
        QTRY_VERIFY(item(window->contentItem(), "shot1"));
        auto point = [window](QString name) {
            auto *control = item(window->contentItem(), name);
            if (!control) return QPoint(-1,-1);
            return control->mapToScene(control->boundingRect().center()).toPoint();
        };
        auto click = [&](QString name) {
            QVERIFY(point(name).x() >= 0);
            QTest::mouseClick(window, Qt::LeftButton, {}, point(name));
        };
        click("shot0");
        QTRY_COMPARE(backend.rows().size(), 2);
        QTRY_VERIFY(point("drag1").y() > point("drag0").y() + 100);
        const QPoint body = point("body0");
        const QPoint destination = point("body1") + QPoint(35,0);
        QTest::mousePress(window, Qt::LeftButton, {}, body);
        QTest::mouseMove(window, destination, 25);
        QTRY_VERIFY(point("card0").x() > body.x()+35);
        QTRY_VERIFY(point("card1").y() < destination.y()-80);
        QTest::keyClick(window, Qt::Key_Escape);
        QTest::mouseMove(window, destination + QPoint(5,0), 15);
        QTest::mouseRelease(window, Qt::LeftButton, {}, destination);
        QTRY_VERIFY(qAbs(point("body0").y()-body.y()) < 2);
        QCOMPARE(window->property("activeIndex").toInt(),0);
        const QPoint from = point("drag1"), to = point("drag0");
        QTest::mousePress(window, Qt::LeftButton, {}, from);
        QTest::mouseMove(window, to, 25);
        QTRY_VERIFY(point("card1").y() < from.y()-80);
        QTRY_VERIFY(point("card0").y() > to.y()+80);
        QCOMPARE(backend.rows().first().toMap()["image"].value<QImage>().pixelColor(52,52), QColor(Qt::blue));
        QTest::mouseRelease(window, Qt::LeftButton, {}, to);
        QTRY_COMPARE(window->property("activeIndex").toInt(),0);
        QTRY_COMPARE(backend.rows().size(), 2);
        QTRY_COMPARE(backend.rows().first().toMap()["image"].value<QImage>().pixelColor(52,52), QColor(Qt::red));
        QTRY_VERIFY(item(window->contentItem(),"down0")->isVisible() && point("down0").y() < window->height()/2+40);
        click("down0");
        QTRY_COMPARE(window->property("activeIndex").toInt(),1);
        QTRY_COMPARE(backend.rows().size(), 2);
        click("undo");
        QTRY_COMPARE(window->property("activeIndex").toInt(),0);
        click("redo");
        QTRY_COMPARE(window->property("activeIndex").toInt(),1);
        QTRY_VERIFY(!backend.busy());
        auto *preview = item(window->contentItem(), "preview");
        QVERIFY(preview);
        QTRY_VERIFY(item(window->contentItem(),"zoomIn")->isVisible());
        click("zoomIn");
        QVERIFY(preview->property("zoom").toReal() > 1);
        click("fit");
        QCOMPARE(preview->property("zoom").toReal(),0.0);
        click("merge");
        QTRY_VERIFY(!backend.busy());
        QVERIFY(!item(window->contentItem(),"merge")->property("checked").toBool());

        auto *help = window->findChild<QObject *>("help");
        QTest::keyClick(window, Qt::Key_Question);
        QTRY_VERIFY(help->property("opened").toBool());
        // A Material popup animates out: `opened` drops at once, `visible` after.
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!help->property("visible").toBool());

        QVERIFY2(warnings.isEmpty(), qPrintable(warnings.join('\n')));
        QCoreApplication::removeTranslator(&translator);
    }
};

QTEST_MAIN(ThreaderTests)
#include "threader_tests.moc"
