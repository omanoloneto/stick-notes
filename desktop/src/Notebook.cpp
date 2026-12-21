#include "Notebook.h"
#include "Language.h"
#include "NoteWindow.h"

#include <QApplication>
#include <QFileDialog>
#include <QMenu>
#include <QMessageBox>
#include <QSet>
#include <QStandardPaths>
#include <QSystemTrayIcon>

Notebook::Notebook(const QString &directory) : store(directory) {
    timer.setSingleShot(true);
    timer.setInterval(400);
    connect(&timer, &QTimer::timeout, this, &Notebook::flush);
    connect(qApp, &QCoreApplication::aboutToQuit, this, &Notebook::flush);
    connect(qApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
        if (state == Qt::ApplicationInactive) flush();
    });
}

Notebook::~Notebook() {
    delete tray;
    delete trayMenu;
    qDeleteAll(windows);
}

bool Notebook::start(bool create) {
    QList<Note> notes;
    const auto result = store.load(notes);
    if (result == NoteStore::Load::Failed) {
        QMessageBox::critical(nullptr, "Sticky Notes",
            label("Cannot read notes or backup. Both files were left untouched.",
                  "Não foi possível ler as notas nem o backup. Os dois arquivos foram preservados.")
                + "\n" + store.error());
        return false;
    }
    if (result == NoteStore::Load::Recovered) {
        QMessageBox::information(nullptr, "Sticky Notes",
            label("Recovered your notes from the backup.", "Suas notas foram recuperadas do backup."));
        scheduleSave();
    }
    setupTray();
    for (const Note &note : notes) open(note);
    if (windows.isEmpty() || create) createNote();
    return true;
}

void Notebook::activate(bool create) {
    if (create || windows.isEmpty()) createNote();
    else showAll();
}

void Notebook::open(const Note &note) {
    auto *window = new NoteWindow(note, windows.size());
    windows.append(window);
    connect(window, &NoteWindow::changed, this, &Notebook::scheduleSave);
    connect(window, &NoteWindow::createRequested, this, &Notebook::createNote);
    connect(window, &NoteWindow::deleteRequested, this, [this, window] { removeNote(window); });
    connect(window, &NoteWindow::showAllRequested, this, &Notebook::showAll);
    connect(window, &NoteWindow::importRequested, this, &Notebook::importSwift);
    connect(window, &NoteWindow::quitRequested, this, &Notebook::quit);
    window->show();
}

void Notebook::createNote() {
    open(Note{});
    windows.last()->present();
    scheduleSave();
}

void Notebook::removeNote(NoteWindow *window) {
    if (!window->snapshot().text.trimmed().isEmpty() &&
        QMessageBox::question(window, "Sticky Notes",
            label("Delete this note permanently?", "Excluir esta nota permanentemente?"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
    windows.removeOne(window);
    scheduleSave();
    if (!flush()) {
        windows.append(window);
        scheduleSave();
        return;
    }
    window->hide();
    window->deleteLater();
    if (windows.isEmpty() && !QSystemTrayIcon::isSystemTrayAvailable()) quit();
}

void Notebook::importSwift() {
    const QString file = QFileDialog::getOpenFileName(QApplication::activeWindow(),
        label("Import Swift notes as plain text", "Importar notas do Swift como texto simples"),
        QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
            + "/co.akari.stickynotes/notes.json", "JSON (*.json *.bak)");
    if (file.isEmpty()) return;
    QList<Note> imported;
    if (!NoteStore::readSwift(file, imported)) {
        QMessageBox::warning(nullptr, "Sticky Notes",
            label("Invalid Swift notes file.", "Arquivo de notas do Swift inválido."));
        return;
    }
    QSet<QString> ids;
    for (auto *window : windows) ids.insert(window->snapshot().id);
    int count = 0;
    for (const auto &note : imported) {
        if (ids.contains(note.id)) continue;
        open(note);
        ++count;
    }
    if (count) scheduleSave();
    if (flush()) QMessageBox::information(nullptr, "Sticky Notes",
        label("Notes imported: %1", "Notas importadas: %1").arg(count));
}

void Notebook::showAll() {
    for (auto *window : windows) window->present();
}

void Notebook::setupTray() {
    if (!QSystemTrayIcon::isSystemTrayAvailable()) return;
    tray = new QSystemTrayIcon(QApplication::windowIcon(), this);
    trayMenu = new QMenu;
    trayMenu->addAction(label("New note", "Nova nota"), this, &Notebook::createNote);
    trayMenu->addAction(label("Show all", "Mostrar todas"), this, &Notebook::showAll);
    trayMenu->addAction(label("Hide all", "Ocultar todas"), this, [this] {
        for (auto *window : windows) window->hide();
        flush();
    });
    auto *list = trayMenu->addMenu(label("Notes", "Notas"));
    connect(list, &QMenu::aboutToShow, this, [this, list] {
        list->clear();
        for (auto *window : windows)
            list->addAction(window->title().replace("&", "&&"), window, &NoteWindow::present);
    });
    trayMenu->addSeparator();
    trayMenu->addAction(label("Quit Sticky Notes", "Sair do Sticky Notes"), this, &Notebook::quit);
    tray->setContextMenu(trayMenu);
    tray->setToolTip("Sticky Notes");
    connect(tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger) activate(false);
    });
    tray->show();
}

void Notebook::scheduleSave() {
    dirty = true;
    timer.start();
}

bool Notebook::flush() {
    if (!dirty) return true;
    if (reportingError) return false;
    timer.stop();
    QList<Note> notes;
    for (auto *window : windows) notes.append(window->snapshot());
    if (!store.save(notes)) {
        reportingError = true;
        QMessageBox::critical(nullptr, "Sticky Notes",
            label("Notes could not be saved.", "Não foi possível salvar as notas.") + "\n" + store.error());
        reportingError = false;
        return false;
    }
    dirty = false;
    return true;
}

void Notebook::quit() {
    if (flush()) QApplication::quit();
}
