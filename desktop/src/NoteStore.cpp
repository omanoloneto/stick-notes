#include "NoteStore.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QSet>

namespace {
QByteArray readFile(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return {};
    return file.readAll();
}

bool writeFile(const QString &path, const QByteArray &data, QString &error) {
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) ||
        !file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner) ||
        file.write(data) != data.size() || !file.commit()) {
        error = path + "\n" + file.errorString();
        return false;
    }
    return true;
}

bool decode(const QByteArray &data, QList<Note> &notes, bool swift = false) {
    const auto root = QJsonDocument::fromJson(data).object();
    if (root["schemaVersion"].toInt() != 1 || !root["notes"].isArray()) return false;
    if (swift ? root.contains("format") : root["format"].toString() != "sticky-notes-qt")
        return false;

    QList<Note> decoded;
    QSet<QString> seen;
    const auto array = root["notes"].toArray();
    for (const auto &value : array) {
        const auto item = value.toObject();
        const auto frame = item["frame"].toObject();
        const QUuid id(item["id"].toString());
        if (id.isNull() || !item["plainText"].isString()) return false;
        Note note;
        note.id = id.toString(QUuid::WithoutBraces);
        if (seen.contains(note.id)) return false;
        seen.insert(note.id);
        note.text = item["plainText"].toString();
        if (!swift) note.html = item["html"].toString();
        note.color = item["colorId"].toString(note.color);
        note.theme = item["themeId"].toString(note.theme);
        note.pinned = item["isAlwaysOnTop"].toBool();
        // Cocoa uses a bottom-left origin. Reflow imported notes on this desktop.
        if (!swift) note.frame = QRect(frame["x"].toInt(), frame["y"].toInt(),
                                       frame["width"].toInt(), frame["height"].toInt());
        decoded.append(note);
    }
    notes = decoded;
    return true;
}

QByteArray encode(const QList<Note> &notes) {
    QJsonArray array;
    for (const auto &note : notes) {
        const auto &r = note.frame;
        const QJsonObject frame{{"x", r.x()}, {"y", r.y()}, {"width", r.width()}, {"height", r.height()}};
        array.append(QJsonObject{{"id", note.id}, {"frame", frame}, {"colorId", note.color},
                                 {"themeId", note.theme}, {"isAlwaysOnTop", note.pinned},
                                 {"plainText", note.text}, {"html", note.html}});
    }
    return QJsonDocument(QJsonObject{{"format", "sticky-notes-qt"}, {"schemaVersion", 1},
                                     {"notes", array}}).toJson(QJsonDocument::Compact);
}
} // namespace

NoteStore::NoteStore(const QString &directory) : path(QDir(directory).filePath("notes.json")) {}

NoteStore::Load NoteStore::load(QList<Note> &notes) {
    writable = true;
    previous.clear();
    if (!QFile::exists(path) && !QFile::exists(path + ".bak")) {
        notes.clear();
        return Load::New;
    }
    const auto data = readFile(path);
    // A newer app may have migrated the file but left a readable old backup.
    // Refuse a downgrade instead of rolling the user back to a stale snapshot.
    const auto root = QJsonDocument::fromJson(data).object();
    if (root["schemaVersion"].toInt() > 1 ||
        (root.contains("format") && root["format"].toString() != "sticky-notes-qt")) {
        writable = false;
        errorMessage = path;
        return Load::Failed;
    }
    if (decode(data, notes)) {
        previous = data;
        return Load::Ready;
    }
    // Never rotate a broken primary over a working backup.
    if (decode(readFile(path + ".bak"), notes)) return Load::Recovered;
    writable = false;
    errorMessage = path;
    return Load::Failed;
}

bool NoteStore::save(const QList<Note> &notes) {
    if (!writable) return false;
    const auto bytes = encode(notes);
    if (bytes == previous) return true;
    if (!previous.isEmpty() && !writeFile(path + ".bak", previous, errorMessage)) return false;
    if (!writeFile(path, bytes, errorMessage)) return false;
    previous = bytes;
    return true;
}

bool NoteStore::readSwift(const QString &file, QList<Note> &notes) {
    return decode(readFile(file), notes, true);
}
