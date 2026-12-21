#include "NoteStore.h"
#include "NoteWindow.h"
#include "Notebook.h"

#include <QApplication>
#include <QClipboard>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMimeData>
#include <QTemporaryDir>
#include <QTest>
#include <QTextEdit>

namespace {
QByteArray bytes(const QString &path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return f.readAll();
}

void write(const QString &path, const QByteArray &data) {
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    QCOMPARE(f.write(data), qint64(data.size()));
}
} // namespace

class NotesTests : public QObject {
    Q_OBJECT

private slots:
    void roundTrip() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        NoteStore store(dir.path());
        QList<Note> notes;
        QCOMPARE(store.load(notes), NoteStore::Load::New);
        Note first;
        first.frame = QRect(-455, 40, 310, 212);
        first.pinned = true;
        first.text = "Café\n☀";
        first.html = "<b>Café</b><br>☀";
        first.color = "purple";
        first.theme = "windows11";
        QVERIFY(store.save({first, Note{}}));
        QCOMPARE(store.load(notes), NoteStore::Load::Ready);
        QCOMPARE(notes.size(), 2);
        QCOMPARE(notes[0].id, first.id);
        QCOMPARE(notes[0].text, first.text);
        QCOMPARE(notes[0].html, first.html);
        QCOMPARE(notes[0].color, first.color);
        QCOMPARE(notes[0].theme, first.theme);
        QCOMPARE(notes[0].frame, first.frame);
        QVERIFY(notes[0].pinned);
        QVERIFY(store.save({}));
        QCOMPARE(store.load(notes), NoteStore::Load::Ready);
        QVERIFY(notes.isEmpty());
    }

    void lastGoodBackupSurvivesRecovery() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        auto file = dir.filePath("notes.json");
        NoteStore store(dir.path());
        QList<Note> notes;
        store.load(notes);
        Note n;
        n.text = "Last good copy";
        QVERIFY(store.save({n}));
        const auto valid = bytes(file);
        QVERIFY(store.save({Note{}}));
        QCOMPARE(bytes(file + ".bak"), valid);
        write(file, "{broken");
        QCOMPARE(store.load(notes), NoteStore::Load::Recovered);
        QCOMPARE(notes.first().text, n.text);
        QVERIFY(store.save(notes));
        QCOMPARE(bytes(file + ".bak"), valid);
        QCOMPARE(bytes(file), valid);
    }

    void invalidFilesBlockOverwrite() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        auto file = dir.filePath("notes.json");
        const QByteArray future = R"({"format":"sticky-notes-qt","schemaVersion":400,"notes":[]})";
        write(file, future);
        write(file + ".bak", "broken");
        NoteStore store(dir.path());
        QList<Note> notes;
        QCOMPARE(store.load(notes), NoteStore::Load::Failed);
        QVERIFY(!store.save({Note{}}));
        QCOMPARE(bytes(file), future);
        QCOMPARE(bytes(file + ".bak"), QByteArray("broken"));
    }

    void newerSchemaIsNotDowngraded() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const auto file = dir.filePath("notes.json");
        NoteStore store(dir.path());
        QList<Note> notes;
        store.load(notes);
        QVERIFY(store.save({Note{}}));
        write(file + ".bak", bytes(file));
        const QByteArray newer = R"({"format":"sticky-notes-qt","schemaVersion":2,"notes":[]})";
        write(file, newer);
        QCOMPARE(store.load(notes), NoteStore::Load::Failed);
        QVERIFY(!store.save(notes));
        QCOMPARE(bytes(file), newer);
    }

    void importSwift() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QByteArray sample = R"({"schemaVersion":1,"notes":[{
            "id":"11223344-1122-3344-5566-000000000000","plainText":"Ligar amanhã",
            "themeId":"ubuntu1404","colorId":"blue","isAlwaysOnTop":true,"rtfData":"AQI="
        }]})";
        auto file = dir.filePath("notes.json");
        write(file, sample);
        QList<Note> notes;
        QVERIFY(NoteStore::readSwift(file, notes));
        QCOMPARE(notes.size(), 1);
        QCOMPARE(notes.first().text, QString("Ligar amanhã"));
        QCOMPARE(notes.first().color, QString("blue"));
        QCOMPARE(notes.first().theme, QString("ubuntu1404"));
        QVERIFY(notes.first().pinned);
        QCOMPARE(bytes(file), sample);
    }

    void restoreGeometry() {
        const QRect primary(0, 0, 1024, 768), left(-1280, 0, 1280, 800);
        const QRect saved(-900, 123, 304, 260);
        QCOMPARE(NoteWindow::safeFrame(saved, 0, {primary, left}), saved);
        QVERIFY(primary.contains(NoteWindow::safeFrame(saved, 0, {primary})));
        QVERIFY(primary.contains(NoteWindow::safeFrame({400,-100,400,450}, 0, {primary})));
        QVERIFY(primary.contains(NoteWindow::safeFrame({0,0,4000,1200}, 0, {primary})));
        QVERIFY(NoteWindow::safeFrame({}, 0, {primary}) != NoteWindow::safeFrame({}, 1, {primary}));
    }

    void richTextAndFallback() {
        Note note;
        note.text = "Texto da nota";
        note.html = "<p></p>";
        NoteWindow window(note, 0);
        auto *editor = window.findChild<QTextEdit *>();
        QVERIFY(editor);
        QCOMPARE(editor->toPlainText(), note.text);
        editor->selectAll();
        editor->setFontWeight(QFont::Bold);
        editor->setFontItalic(true);
        editor->setFontUnderline(true);
        const Note saved = window.snapshot();
        NoteWindow restored(saved, 0);
        auto *out = restored.findChild<QTextEdit *>();
        QVERIFY(out);
        QCOMPARE(out->toPlainText(), note.text);
        QVERIFY(out->fontItalic());
        QVERIFY(out->fontUnderline());
        QCOMPARE(out->fontWeight(), int(QFont::Bold));
    }

    void pasteAsPlainText() {
        NoteWindow window(Note{}, 0);
        auto *editor = window.findChild<QTextEdit *>();
        auto *data = new QMimeData;
        data->setText("Café");
        data->setHtml("<b>Café</b>");
        QApplication::clipboard()->setMimeData(data);
        editor->paste();
        QCOMPARE(editor->toPlainText(), QString("Café"));
        QVERIFY(editor->fontWeight() != QFont::Bold);
    }

    void autosaveAndReopen() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const auto file = dir.filePath("notes.json");
        {
            Notebook notebook(dir.path());
            QVERIFY(notebook.start(false));
            NoteWindow *window = nullptr;
            for (auto *widget : QApplication::topLevelWidgets())
                if (auto *note = qobject_cast<NoteWindow *>(widget)) window = note;
            QVERIFY(window);
            window->findChild<QTextEdit *>()->insertPlainText("Lista");
            notebook.activate(true);
            QTRY_VERIFY_WITH_TIMEOUT(bytes(file).contains("Lista"), 2000);
        }
        QList<Note> notes;
        QCOMPARE(NoteStore(dir.path()).load(notes), NoteStore::Load::Ready);
        QCOMPARE(notes.size(), 2);
        QCOMPARE(notes.first().text, QString("Lista"));
    }
};

QTEST_MAIN(NotesTests)
#include "NotesTests.moc"
