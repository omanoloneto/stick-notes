#include "NoteWindow.h"
#include "Language.h"

#include <QActionGroup>
#include <QApplication>
#include <QCloseEvent>
#include <QHBoxLayout>
#include <QMenu>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QScreen>
#include <QSizeGrip>
#include <QTextEdit>
#include <QTextBlock>
#include <QToolButton>
#include <QWindow>

namespace {
struct Paper {
    const char *id, *name, *pt, *body, *band, *ink;
};
constexpr Paper papers[] = {
    {"yellow", "Yellow", "Amarelo", "#fff4ad", "#ffe87c", "#423814"},
    {"blue", "Blue", "Azul", "#cceaff", "#addaff", "#19354c"},
    {"green", "Green", "Verde", "#d9f3be", "#bce499", "#283c20"},
    {"pink", "Pink", "Rosa", "#ffd6e4", "#ffbdd5", "#482338"},
    {"purple", "Purple", "Roxo", "#e7dafe", "#d4befe", "#35274d"},
    {"white", "White", "Branco", "#fcfcf9", "#ecece8", "#30302c"}
};

struct Style {
    const char *id, *name;
    int radius, height;
    const char *font;
};
constexpr Style styles[] = {
    {"ubuntuModern", "Ubuntu Modern", 12, 36, "Ubuntu"},
    {"ubuntu1404", "Ubuntu Classic", 6, 32, "Ubuntu"},
    {"windows7", "Windows 7", 5, 30, "Segoe Print"},
    {"windows8", "Windows 8", 0, 32, "Segoe UI"},
    {"windows10", "Windows 10", 0, 34, "Segoe UI"},
    {"windows11", "Windows 11", 9, 36, "Segoe UI Variable"},
    {"osxMavericks", "macOS Classic", 3, 30, "Helvetica Neue"},
    {"macGlass", "macOS Modern", 15, 36, "Helvetica Neue"}
};

enum class Symbol { Add, Pin, More, Close };
class Tool final : public QToolButton {
public:
    Tool(Symbol symbol, const QString &name, QWidget *parent) : QToolButton(parent), symbol(symbol) {
        setToolTip(name);
        setAccessibleName(name);
        setFixedSize(28, 28);
        setCursor(Qt::PointingHandCursor);
        setFocusPolicy(Qt::TabFocus);
        setAutoRaise(true);
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const QColor ink = palette().color(QPalette::ButtonText);
        if (underMouse() || isChecked() || hasFocus()) {
            QColor fill(ink);
            fill.setAlpha(isDown() || isChecked() ? 54 : 28);
            p.setPen(Qt::NoPen);
            p.setBrush(fill);
            p.drawRoundedRect(rect().adjusted(1,1,-1,-1), 7, 7);
        }
        p.setPen(QPen(ink, 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        p.translate(14, 14);
        switch (symbol) {
        case Symbol::Add:
            p.drawLine(-6, 0, 6, 0);
            p.drawLine(0, -6, 0, 6);
            break;
        case Symbol::Close:
            p.drawLine(-4, -4, 4, 4);
            p.drawLine(4, -4, -4, 4);
            break;
        case Symbol::More:
            p.setBrush(ink);
            p.setPen(Qt::NoPen);
            for (int x : {-5, 0, 5}) p.drawEllipse(QPointF(x, 0), 1.45, 1.45);
            break;
        case Symbol::Pin:
            if (!isChecked()) p.rotate(35);
            if (isChecked()) p.setBrush(ink);
            p.drawPolygon(QPolygonF{{-4,-7}, {4,-7}, {3,-5}, {3,-1}, {5,2}, {-5,2}, {-3,-1}, {-3,-5}});
            p.drawLine(0, 2, 0, 7);
            break;
        }
    }
private:
    Symbol symbol;
};

class Grip final : public QSizeGrip {
public:
    using QSizeGrip::QSizeGrip;
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setOpacity(0.45);
        p.setPen(QPen(palette().windowText(), 1.4, Qt::SolidLine, Qt::RoundCap));
        for (int i : {4, 8}) p.drawLine(12 - i, 12, 12, 12 - i);
    }
};

class Editor final : public QTextEdit {
public:
    using QTextEdit::QTextEdit;
    void insertFromMimeData(const QMimeData *source) override {
        if (source->hasText()) insertPlainText(source->text());
    }
    bool canInsertFromMimeData(const QMimeData *source) const override { return source->hasText(); }
};

bool wayland() {
    return QGuiApplication::platformName().startsWith("wayland");
}
} // namespace

QRect NoteWindow::safeFrame(QRect saved, int index, const QList<QRect> &screens) {
    if (screens.isEmpty()) return saved.isValid() ? saved : QRect(60, 60, 304, 260);
    const QRect primary = screens.first();
    QRect target = primary;
    bool visible = false;
    if (saved.isValid()) {
        for (const auto &screen : screens) {
            const auto header = screen.intersected(QRect(saved.topLeft(), QSize(saved.width(), 32)));
            if (header.width() >= 100 && header.height() >= 20) {
                visible = true;
                target = screen;
                break;
            }
        }
    }
    const QSize size = (saved.isValid() ? saved.size() : QSize(304, 260))
                           .expandedTo(QSize(204, 146)).boundedTo(target.size());
    const int step = 42 + 28 * (index % 8);
    QPoint pos = visible ? saved.topLeft() : target.topLeft() + QPoint(step, step);
    pos.setX(qBound(target.left(), pos.x(), target.right() + 1 - size.width()));
    pos.setY(qBound(target.top(), pos.y(), target.bottom() + 1 - size.height()));
    return QRect(pos, size);
}

NoteWindow::NoteWindow(const Note &initial, int index)
    : QWidget(nullptr, Qt::Window | Qt::FramelessWindowHint), note(initial) {
    setAttribute(Qt::WA_TranslucentBackground);
    setMinimumSize(204, 146);
    setWindowFlag(Qt::WindowStaysOnTopHint, note.pinned);
    setWindowIcon(QApplication::windowIcon());
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    auto *sheet = new QWidget(this);
    sheet->setObjectName("paper");
    layout->addWidget(sheet);
    auto *body = new QVBoxLayout(sheet);
    body->setContentsMargins(1, 1, 1, 1);
    body->setSpacing(0);

    bar = new QWidget(sheet);
    bar->setObjectName("header");
    bar->setCursor(Qt::OpenHandCursor);
    bar->installEventFilter(this);
    tools = new QHBoxLayout(bar);
    tools->setContentsMargins(5, 1, 5, 1);
    tools->setSpacing(1);
    auto *add = new Tool(Symbol::Add, label("New note", "Nova nota"), bar);
    pin = new Tool(Symbol::Pin, label("Keep on top", "Manter no topo"), bar);
    pin->setCheckable(true);
    pin->setChecked(note.pinned);
    auto *more = new Tool(Symbol::More, label("Options", "Opções"), bar);
    auto *remove = new Tool(Symbol::Close, label("Delete note", "Excluir nota"), bar);
    tools->addWidget(add);
    tools->addStretch();
    tools->addWidget(pin);
    tools->addWidget(more);
    tools->addWidget(remove);
    body->addWidget(bar);
    editor = new Editor(sheet);
    editor->setAccessibleName(label("Note text", "Texto da nota"));
    editor->setFrameStyle(QFrame::NoFrame);
    editor->setPlaceholderText(label("Write a note…", "Escreva uma nota…"));
    editor->document()->setDocumentMargin(13);
    editor->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    editor->setTabChangesFocus(false);
    body->addWidget(editor, 1);
    auto *grip = new Grip(sheet);
    grip->setFixedSize(19, 18);
    body->addWidget(grip, 0, Qt::AlignRight);

    makeMenu();
    applyStyle();
    if (!note.html.isEmpty()) editor->setHtml(note.html);
    if (editor->toPlainText() != note.text) editor->setPlainText(note.text);
    editor->moveCursor(QTextCursor::End);
    setWindowTitle(title());

    QList<QRect> screens;
    for (auto *screen : QGuiApplication::screens()) screens.append(screen->availableGeometry());
    note.frame = safeFrame(note.frame, index, screens);
    resize(note.frame.size());
    if (!wayland()) move(note.frame.topLeft());

    connect(add, &QToolButton::clicked, this, &NoteWindow::createRequested);
    connect(remove, &QToolButton::clicked, this, &NoteWindow::deleteRequested);
    connect(pin, &QToolButton::toggled, this, &NoteWindow::setPinned);
    connect(more, &QToolButton::clicked, this, [this, more] {
        menu->popup(more->mapToGlobal(QPoint(0, more->height())));
    });
    connect(editor, &QTextEdit::textChanged, this, [this] {
        setWindowTitle(title());
        emit changed();
    });
    setFocusProxy(editor);
    editor->setFocus(Qt::OtherFocusReason);
}

void NoteWindow::applyStyle() {
    const Paper *paper = &papers[0];
    for (const auto &p : papers) if (note.color == p.id) paper = &p;
    const Style *style = &styles[0];
    for (const auto &s : styles) if (note.theme == s.id) style = &s;
    const bool unity = note.theme == "ubuntu1404";
    const QString ink = paper->ink;
    const QString base = paper->body;
    QString header = unity ? "#3c3b37" : paper->band;
    const QString control = unity ? "#ffffff" : ink;
    const QString separator = note.theme == "windows10" ? "#0078d7" : "rgba(0,0,0,12)";
    if (note.theme == "osxMavericks" || note.theme == "macGlass")
        header = "qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #ffffff,stop:1 " + header + ")";
    bar->setFixedHeight(style->height);
    tools->setDirection(unity ? QBoxLayout::RightToLeft : QBoxLayout::LeftToRight);
    setStyleSheet(QString(
        "QWidget#paper { background:%1; color:%2; border:1px solid rgba(0,0,0,48); border-radius:%3px; }"
        "QWidget#header { background:%4; border-top-left-radius:%5px; border-top-right-radius:%5px;"
        " border-bottom:1px solid %6; }"
        "QToolButton { color:%7; }"
        "QTextEdit { background:transparent; border:0; color:%2; selection-background-color:#375a83;"
        " selection-color:white; }"
        "QScrollBar:vertical { width:7px; background:transparent; margin:4px 1px; }"
        "QScrollBar::handle:vertical { min-height:16px; background:rgba(0,0,0,55); border-radius:3px; }"
        "QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical { height:0; }"
        "QSizeGrip { color:%2; }")
        .arg(base, ink).arg(style->radius).arg(header).arg(qMax(0, style->radius-1))
        .arg(separator, control));
    QFont font = QApplication::font();
    font.setFamilies({QString::fromUtf8(style->font), font.family()});
    font.setPointSizeF(12);
    editor->setFont(font);
    auto palette = editor->palette();
    QColor hint(ink);
    hint.setAlpha(150);
    palette.setColor(QPalette::PlaceholderText, hint);
    editor->setPalette(palette);
    // Without an X11 compositor the transparent corners would be black.
    if (qApp->platformName() == "xcb") updateShape();
}

void NoteWindow::makeMenu() {
    menu = new QMenu(this);
    auto command = [this](QMenu *parent, const QString &text, const QKeySequence &key, auto callback) {
        auto *action = parent->addAction(text);
        action->setShortcut(key);
        addAction(action);
        connect(action, &QAction::triggered, this, callback);
    };
    command(menu, label("New note", "Nova nota"), QKeySequence::New, &NoteWindow::createRequested);
    command(menu, label("Show all", "Mostrar todas"), QKeySequence("Ctrl+Shift+A"), &NoteWindow::showAllRequested);
    menu->addSeparator();
    auto *colors = menu->addMenu(label("Color", "Cor"));
    auto *colorGroup = new QActionGroup(colors);
    for (const auto &p : papers) {
        QPixmap swatch(16,16);
        swatch.fill(QColor(p.band));
        auto *action = colors->addAction(QIcon(swatch), label(p.name, p.pt));
        colorGroup->addAction(action);
        action->setCheckable(true);
        action->setChecked(note.color == p.id);
        connect(action, &QAction::triggered, this, [this, p] {
            note.color = p.id;
            applyStyle();
            emit changed();
        });
    }
    auto *themes = menu->addMenu(label("Theme", "Tema"));
    auto *themeGroup = new QActionGroup(themes);
    for (const auto &s : styles) {
        auto *action = themes->addAction(s.name);
        themeGroup->addAction(action);
        action->setCheckable(true);
        action->setChecked(note.theme == s.id);
        connect(action, &QAction::triggered, this, [this, s] {
            note.theme = s.id;
            applyStyle();
            emit changed();
        });
    }
    auto *format = menu->addMenu(label("Format", "Formatar"));
    command(format, label("Bold", "Negrito"), QKeySequence::Bold, [this] {
        editor->setFontWeight(editor->fontWeight() >= QFont::Bold ? QFont::Normal : QFont::Bold);
    });
    command(format, label("Italic", "Itálico"), QKeySequence::Italic,
            [this] { editor->setFontItalic(!editor->fontItalic()); });
    command(format, label("Underline", "Sublinhado"), QKeySequence::Underline,
            [this] { editor->setFontUnderline(!editor->fontUnderline()); });
    command(format, label("Strikethrough", "Tachado"), QKeySequence("Ctrl+T"), [this] {
        QTextCharFormat f;
        f.setFontStrikeOut(!editor->currentCharFormat().fontStrikeOut());
        editor->mergeCurrentCharFormat(f);
    });
    command(menu, label("Keep on top", "Manter no topo"), QKeySequence("Ctrl+Shift+P"),
            [this] { pin->toggle(); });
    menu->addSeparator();
    menu->addAction(label("Import Swift notes…", "Importar notas do Swift…"), this, &NoteWindow::importRequested);
    command(menu, label("Delete note", "Excluir nota"), QKeySequence("Ctrl+Shift+Backspace"),
            &NoteWindow::deleteRequested);
    command(menu, label("Quit Sticky Notes", "Sair do Sticky Notes"), QKeySequence("Ctrl+Q"),
            &NoteWindow::quitRequested);
}

void NoteWindow::setPinned(bool pinned) {
    note.pinned = pinned;
    auto oldPosition = pos();
    setWindowFlag(Qt::WindowStaysOnTopHint, pinned);
    if (!wayland()) move(oldPosition);
    present();
    emit changed();
}

void NoteWindow::present() {
    if (isMinimized()) showNormal();
    else show();
    if (!wayland()) raise();
    activateWindow();
    editor->setFocus();
}

Note NoteWindow::snapshot() const {
    Note result = note;
    result.text = editor->toPlainText();
    result.html = editor->toHtml();
    result.frame.setSize(size());
    if (!wayland()) result.frame.moveTopLeft(pos());
    return result;
}

QString NoteWindow::title() const {
    const auto line = editor->document()->firstBlock().text().simplified().left(48);
    return line.isEmpty() ? QStringLiteral("Sticky Notes") : line;
}

void NoteWindow::contextMenuEvent(QContextMenuEvent *event) {
    menu->popup(event->globalPos());
}

bool NoteWindow::eventFilter(QObject *target, QEvent *event) {
    if (target != bar) return QWidget::eventFilter(target, event);
    if (event->type() == QEvent::MouseButtonPress) {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (mouse->button() == Qt::LeftButton) {
            dragOffset = mouse->globalPosition().toPoint() - pos();
            dragging = !windowHandle()->startSystemMove() && !wayland();
            return true;
        }
    } else if (event->type() == QEvent::MouseMove && dragging) {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (mouse->buttons().testFlag(Qt::LeftButton))
            move(mouse->globalPosition().toPoint() - dragOffset);
        return true;
    } else if (event->type() == QEvent::MouseButtonRelease) {
        dragging = false;
    }
    return QWidget::eventFilter(target, event);
}

void NoteWindow::moveEvent(QMoveEvent *event) {
    QWidget::moveEvent(event);
    if (isVisible() && !wayland()) emit changed();
}

void NoteWindow::updateShape() {
    int radius = styles[0].radius;
    for (const auto &s : styles) if (note.theme == s.id) radius = s.radius;
    if (!radius) {
        clearMask();
        return;
    }
    QPainterPath shape;
    shape.addRoundedRect(rect(), radius, radius);
    setMask(QRegion(shape.toFillPolygon().toPolygon()));
}

void NoteWindow::resizeEvent(QResizeEvent *event) {
    if (qApp->platformName() == "xcb") updateShape();
    QWidget::resizeEvent(event);
    if (isVisible()) emit changed();
}

void NoteWindow::closeEvent(QCloseEvent *event) {
    // The window manager's close command exits safely. Only the × button deletes.
    event->ignore();
    emit quitRequested();
}
