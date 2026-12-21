#pragma once

#include "NoteStore.h"
#include <QWidget>

class QBoxLayout;
class QMenu;
class QTextEdit;
class QToolButton;

class NoteWindow : public QWidget {
    Q_OBJECT
public:
    explicit NoteWindow(const Note &note, int index);
    Note snapshot() const;
    QString title() const;
    void present();
    static QRect safeFrame(QRect saved, int index, const QList<QRect> &screens);

signals:
    void changed();
    void createRequested();
    void deleteRequested();
    void importRequested();
    void showAllRequested();
    void quitRequested();

protected:
    bool eventFilter(QObject *target, QEvent *event) override;
    void moveEvent(QMoveEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void closeEvent(QCloseEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;

private:
    void applyStyle();
    void updateShape();
    void makeMenu();
    void setPinned(bool pinned);

    Note note;
    QTextEdit *editor;
    QWidget *bar;
    QBoxLayout *tools;
    QToolButton *pin;
    QMenu *menu;
    QPoint dragOffset;
    bool dragging = false;
};
