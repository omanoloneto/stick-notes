#pragma once

#include "NoteStore.h"
#include <QObject>
#include <QTimer>

class QMenu;
class NoteWindow;
class QSystemTrayIcon;

class Notebook : public QObject {
public:
    explicit Notebook(const QString &directory);
    ~Notebook() override;
    bool start(bool create);
    void activate(bool create);

private:
    void open(const Note &note);
    void createNote();
    void removeNote(NoteWindow *window);
    void importSwift();
    void showAll();
    void setupTray();
    void scheduleSave();
    bool flush();
    void quit();

    NoteStore store;
    QList<NoteWindow *> windows;
    QTimer timer;
    QSystemTrayIcon *tray = nullptr;
    QMenu *trayMenu = nullptr;
    bool dirty = false;
    bool reportingError = false;
};
