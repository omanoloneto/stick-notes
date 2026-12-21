#pragma once

#include <QList>
#include <QRect>
#include <QString>
#include <QUuid>

struct Note {
    QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    QString text;
    QString html;
    QString color = "yellow";
    QString theme = "ubuntuModern";
    QRect frame;
    bool pinned = false;
};

class NoteStore {
public:
    explicit NoteStore(const QString &directory);

    enum class Load { New, Ready, Recovered, Failed };
    Load load(QList<Note> &notes);
    bool save(const QList<Note> &notes);
    static bool readSwift(const QString &file, QList<Note> &notes);
    QString error() const { return errorMessage; }

private:
    QString path;
    QString errorMessage;
    QByteArray previous;
    bool writable = false;
};
