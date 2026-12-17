#ifdef _MSC_VER
#pragma execution_character_set("utf-8")
#endif
// Qt6 Widgets, C++20. No Q_OBJECT, so moc is not needed.
#include <QtWidgets>
#include <algorithm>
#include <cmath>
#include "Diamond_Game.h"
#include "FourInARow_Game.h"
#include "Infinity_Game.h"
#include "Memory_Game.h"
#include "Misere_Game.h"
#include "Numerical_Game.h"
#include "Pyramid_Game.h"
#include "SUS_Game.h"
#include "WordXO_Game.h"
#include "XO4x4_Game.h"
#include "XO5x5_Game.h"

enum Id { Four, XO4, Diamond, Infinity, Memory, Misere, Numerical, Pyramid, SUS, Word, XO5 };
static const char* NAMES[] = {"Four in a Row", "4×4 Tic Tac Toe", "Diamond", "Infinity XO", "Memory Game",
                              "Misère XO", "Numerical", "Pyramid", "SUS", "Word XO", "5×5 Tic Tac Toe"};

static void text(QPainter& p, QRectF r, const QString& s, int px, QColor c = Qt::white, int flags = Qt::AlignCenter) {
    QFont f("Segoe UI"); f.setPixelSize(px); f.setBold(true);
    p.setFont(f); p.setPen(c); p.drawText(r, flags, s);
}
static void box(QPainter& p, QRectF r, QColor a, QColor b, QColor edge, qreal radius = 18, qreal w = 2) {
    QLinearGradient g(r.topLeft(), r.bottomLeft());
    g.setColorAt(0, a); g.setColorAt(1, b);
    p.setBrush(g); p.setPen(QPen(edge, w)); p.drawRoundedRect(r, radius, radius);
}
static void disc(QPainter& p, QPointF c, qreal rad, QColor col) {
    QRadialGradient g(c - QPointF(rad / 3, rad / 3), rad * 1.6);
    g.setColorAt(0, col.lighter(160)); g.setColorAt(1, col.darker(130));
    p.setPen(Qt::NoPen); p.setBrush(g); p.drawEllipse(c, rad, rad);
}

// Fast computer player: alpha-beta + iterative deepening, never thinks longer than 0.3 s
template <class T>
class FastAI : public bgf::Player<T> {
    QDeadlineTimer limit;
    int search(const bgf::Board<T>& b, T me, T opp, int depth, int alpha, int beta) {
        bgf::Player<T> self("a", me, bgf::PlayerType::AI), other("b", opp, bgf::PlayerType::AI);
        int best = -100000;
        for (const auto& m : b.get_valid_moves(me)) {
            auto c = b.clone();
            if (!c->update_board(m)) continue;
            int v = 0;
            if (c->is_win(self)) v = 1000 + depth;
            else if (c->is_win(other) || c->is_lose(self)) v = -1000 - depth;
            else if (c->is_draw(self)) v = 0;
            else if (depth > 0 && !limit.hasExpired()) v = -search(*c, opp, me, depth - 1, -beta, -alpha);
            else if (auto* sus = dynamic_cast<SUSBoard*>(c.get()))
                v = (me == T('S') ? 1 : -1) * (sus->get_S_score() - sus->get_U_score()) * 10;
            best = qMax(best, v);
            alpha = qMax(alpha, v);
            if (alpha >= beta) break;
        }
        return best == -100000 ? 0 : best;
    }
public:
    FastAI(std::string n, T s) : bgf::Player<T>(std::move(n), s, bgf::PlayerType::AI) {}
    std::optional<bgf::Move<T>> choose_move() override {
        const auto* b = this->get_board_ptr();
        T me = this->get_symbol(), opp;
        if constexpr (std::is_same_v<T, int>) opp = 3 - me;
        else opp = me == 'X' ? 'O' : me == 'O' ? 'X' : me == 'S' ? 'U' : 'S';
        auto moves = b->get_valid_moves(me);
        if (moves.empty()) return std::nullopt;
        std::shuffle(moves.begin(), moves.end(), *QRandomGenerator::global());
        bgf::Player<T> self("a", me, bgf::PlayerType::AI), other("b", opp, bgf::PlayerType::AI);
        limit.setRemainingTime(150);
        auto best = moves.front();
        for (int depth = 0; depth < 25 && !limit.hasExpired(); ++depth) {
            int top = -100000;
            auto found = best;
            for (const auto& m : moves) {
                auto c = b->clone();
                if (!c->update_board(m)) continue;
                int v = c->is_win(self) ? 2000 : (c->is_win(other) || c->is_lose(self)) ? -2000
                        : c->is_draw(self) ? 0 : -search(*c, opp, me, depth, -100000, -top);
                if (v > top) { top = v; found = m; }
            }
            if (depth == 0 || !limit.hasExpired()) best = found;
        }
        return best;
    }
};

struct Setup { QString name[2] = {"Player 1", "Player 2"}; int mode = 1; bool second = false; };


// Full-screen "versus" screen: names, symbols and opponent type
class SetupScreen : public QWidget {
    Id id;
public:
    Setup cfg;
    std::function<void(bool)> finished;
private:
    QLineEdit names[2];
    QPointF mouse;
    static QRectF panel(int p) { return QRectF(p ? 760 : 120, 140, 400, 390); }
    static QRectF token(int p, int k) { return QRectF(panel(p).left() + 55 + k * 160, 340, 130, 130); }
    static QRectF pill(int m) { return QRectF(325 + m * 215, 555, 200, 52); }
    const QRectF start{490, 630, 300, 66}, back{40, 36, 130, 46};

    QTransform view() const {
        qreal s = qMin(width() / 1280.0, height() / 720.0);
        return QTransform(s, 0, 0, s, (width() - 1280 * s) / 2, (height() - 720 * s) / 2);
    }
    void resizeEvent(QResizeEvent*) override {
        for (int p = 0; p < 2; ++p) {
            QRect r = view().mapRect(QRectF(panel(p).left() + 40, 230, 320, 58)).toRect();
            names[p].setGeometry(r);
            QFont f("Segoe UI"); f.setBold(true); f.setPixelSize(qMax(10, r.height() * 2 / 5));
            names[p].setFont(f);
        }
    }
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
        p.fillRect(rect(), QColor("#100d2b"));
        p.setTransform(view());
        QLinearGradient bg(0, 0, 1280, 720);
        bg.setColorAt(0.0, QColor("#17123d"));
        bg.setColorAt(0.55, QColor("#111b3c"));
        bg.setColorAt(1.0, QColor("#241044"));
        p.fillRect(QRectF(0, 0, 1280, 720), bg);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(112, 76, 210, 22)); p.drawEllipse(QRectF(-150, -190, 520, 520));
        p.setBrush(QColor(45, 132, 220, 18)); p.drawEllipse(QRectF(930, 430, 520, 520));
        text(p, QRectF(0, 35, 1280, 70), NAMES[id], 52, QColor("#e9dcff"));
        const QColor tone[2] = {QColor("#2f7dff"), QColor("#ff4d6d")};
        for (int who = 0; who < 2; ++who) {
            QRectF r = panel(who);
            box(p, r, QColor(40, 28, 110, 225), QColor(20, 12, 60, 235), tone[who], 30, 4);
            text(p, QRectF(r.left(), 160, r.width(), 45), who == 0 ? "You" : "Opponent", 30, tone[who].lighter(140));
            if (id == Word) { text(p, QRectF(r.left(), 340, r.width(), 130), "A–Z", 70, QColor("#ffd33d")); continue; }
            text(p, QRectF(r.left(), 300, r.width(), 30), id == Four ? "Pick a color" : "Pick a symbol", 18, QColor("#c9b8ff"));
            for (int k = 0; k < 2; ++k) {
                QRectF t = token(who, k);
                bool on = (who == 0) == (k == int(cfg.second));
                if (t.contains(mouse)) t.adjust(-5, -5, 5, 5);
                box(p, t, QColor(on ? "#8b45f5" : "#2b1d70"), QColor(on ? "#4c1db0" : "#1b1250"), QColor(on ? "#ffd33d" : "#6b55c9"), 26, on ? 5 : 2);
                if (id == Four) disc(p, t.center(), 40, QColor(k ? "#ffb020" : "#e8323c"));
                else {
                    const char* mark = id == SUS ? (k ? "U" : "S") : id == Numerical ? (k ? "2 4 6" : "1 3 5") : (k ? "O" : "X");
                    text(p, t, mark, id == Numerical ? 34 : 72, on ? QColor(Qt::white) : QColor("#8f7fd0"));
                }
            }
        }
        disc(p, QPointF(640, 335), 68, QColor("#8b45f5"));
        text(p, QRectF(560, 300, 160, 70), "VS", 52, QColor("#ffd33d"));
        const char* modes[] = {"A friend", "Computer", "Random bot"};
        for (int m = 0; m < 3; ++m) {
            bool on = m == cfg.mode;
            box(p, pill(m), QColor(on ? "#a66bff" : "#2b1d70"), QColor(on ? "#6a2ad0" : "#1b1250"), QColor(on || pill(m).contains(mouse) ? "#ffffff" : "#6b55c9"), 26);
            text(p, pill(m), modes[m], 21);
        }
        box(p, start, QColor(start.contains(mouse) ? "#ffc94d" : "#ffb020"), QColor("#e8590c"), QColor("#fff3bf"), 33, 3);
        text(p, start, "▶  Let’s play", 28);
        box(p, back, QColor(back.contains(mouse) ? "#8b45f5" : "#4a2bb0"), QColor("#2a1670"), QColor("#b794f6"), 23);
        text(p, back, "← Menu", 18);
    }
    void mouseMoveEvent(QMouseEvent* e) override { mouse = view().inverted().map(e->position()); update(); }
    void mousePressEvent(QMouseEvent* e) override {
        QPointF at = view().inverted().map(e->position());
        for (int who = 0; who < 2; ++who)
            for (int k = 0; k < 2; ++k)
                if (id != Word && token(who, k).contains(at)) cfg.second = (who == 0) == (k == 1);
        for (int m = 0; m < 3; ++m)
            if (pill(m).contains(at)) { cfg.mode = m; hints(); }
        if (back.contains(at)) { finished(false); return; }
        if (start.contains(at)) { finish(); return; }
        update();
    }
    void hints() { names[1].setPlaceholderText(cfg.mode == 1 ? "Computer" : cfg.mode == 2 ? "Lucky Bot" : "Friend’s name"); }
    void finish() {
        for (int p = 0; p < 2; ++p) {
            QString typed = names[p].text().trimmed();
            cfg.name[p] = !typed.isEmpty() ? typed : p == 0 ? "Player 1" : names[1].placeholderText() == "Friend’s name" ? "Player 2" : names[1].placeholderText();
        }
        finished(true);
    }
public:
    SetupScreen(QWidget* parent, Id game, const Setup& setup = {}) : QWidget(parent), id(game), cfg(setup) {
        setMouseTracking(true);
        for (int p = 0; p < 2; ++p) {
            names[p].setParent(this);
            names[p].setMaxLength(14);
            names[p].setAlignment(Qt::AlignCenter);
            names[p].setStyleSheet("background:rgba(255,255,255,28);color:white;border:2px solid #b794f6;border-radius:14px");
            if (cfg.name[p] != "Player 1" && cfg.name[p] != "Player 2" && cfg.name[p] != "Computer" && cfg.name[p] != "Lucky Bot")
                names[p].setText(cfg.name[p]);
        }
        names[0].setPlaceholderText("Your name");
        hints();
    }
};

// Everything is drawn on a 1280x720 canvas and scaled to the window.
class Canvas : public QWidget {
protected:
    QPointF mouse;
    QPixmap cache;
    Canvas() { setMouseTracking(true); }
    QTransform view() const {
        qreal s = qMin(width() / 1280.0, height() / 720.0);
        return QTransform(s, 0, 0, s, (width() - 1280 * s) / 2, (height() - 720 * s) / 2);
    }
    virtual void draw(QPainter&) = 0;
    virtual void click(QPointF) {}
    void paintEvent(QPaintEvent*) override {
        if (cache.size() != size()) {
            cache = QPixmap(size());
            cache.fill(QColor("#100d2b"));
            QPainter b(&cache);
            b.setRenderHint(QPainter::Antialiasing);
            QLinearGradient bg(0, 0, cache.width(), cache.height());
            bg.setColorAt(0.0, QColor("#17123d"));
            bg.setColorAt(0.55, QColor("#111b3c"));
            bg.setColorAt(1.0, QColor("#241044"));
            b.fillRect(cache.rect(), bg);
            b.setPen(Qt::NoPen);
            b.setBrush(QColor(112, 76, 210, 22)); b.drawEllipse(QRectF(-150, -190, 520, 520));
            b.setBrush(QColor(45, 132, 220, 18)); b.drawEllipse(QRectF(cache.width()-350, cache.height()-230, 520, 520));
        }
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.drawPixmap(0, 0, cache);
        p.setTransform(view());
        draw(p);
    }
    void mouseMoveEvent(QMouseEvent* e) override { mouse = view().inverted().map(e->position()); update(); }
    void mousePressEvent(QMouseEvent* e) override { click(view().inverted().map(e->position())); update(); }
};

// Clean text-first game launcher. No external artwork or images.h required.
class Menu : public Canvas {
    int selected = -1;
    int hover = -1;

    static QRectF card(int i) {
        const qreal left = 74, top = 168, w = 266, h = 112, gapX = 20, gapY = 18;
        const int row = i / 4, col = i % 4;
        return QRectF(left + col * (w + gapX), top + row * (h + gapY), w, h);
    }
    static QRectF playButton() { return QRectF(475, 584, 330, 68); }

    void drawCard(QPainter& p, int i) {
        QRectF r = card(i);
        const bool isSelected = (selected == i);
        const bool isHover = (hover == i);
        QColor edge = isSelected ? QColor("#d9b8ff") : isHover ? QColor("#9b82ff") : QColor("#514b91");
        QLinearGradient fill(r.topLeft(), r.bottomRight());
        fill.setColorAt(0, isSelected ? QColor("#40317c") : QColor("#242b62"));
        fill.setColorAt(1, isSelected ? QColor("#29205c") : QColor("#191b43"));
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, 55)); p.drawRoundedRect(r.translated(0, 5), 19, 19);
        p.setBrush(fill); p.setPen(QPen(edge, isSelected ? 2.8 : 1.4));
        p.drawRoundedRect(r, 18, 18);
        if (isSelected) {
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(QColor(176, 119, 255, 75), 8));
            p.drawRoundedRect(r.adjusted(3, 3, -3, -3), 17, 17);
        }
        // Small numbered marker gives every card a visual identity without raster images.
        QRectF number(r.left()+17, r.top()+17, 34, 34);
        QLinearGradient badge(number.topLeft(), number.bottomRight());
        badge.setColorAt(0, QColor("#9b70f5")); badge.setColorAt(1, QColor("#5c45c5"));
        p.setBrush(badge); p.setPen(Qt::NoPen); p.drawRoundedRect(number, 11, 11);
        text(p, number, QString::number(i+1), 16, QColor("#ffffff"));
        QRectF title = r.adjusted(62, 8, -12, -8);
        text(p, title, QString::fromUtf8(NAMES[i]), 20, QColor("#f4efff"), Qt::AlignVCenter | Qt::AlignLeft);
        if (isSelected) {
            text(p, QRectF(r.right()-34, r.top()+8, 22, 22), "✓", 17, QColor("#d8c2ff"));
        }
    }

    void draw(QPainter& p) override {
        // Soft decorative lights, kept subtle so the cards remain the focus.
        QRadialGradient light(QPointF(640, 55), 440);
        light.setColorAt(0, QColor(123, 83, 220, 45));
        light.setColorAt(1, QColor(123, 83, 220, 0));
        p.setPen(Qt::NoPen); p.setBrush(light); p.drawEllipse(QRectF(200, -300, 880, 650));

        // Simple dice mark drawn with vector shapes (no image assets).
        QRectF die(82, 43, 54, 54);
        QLinearGradient dg(die.topLeft(), die.bottomRight());
        dg.setColorAt(0, QColor("#b89aff")); dg.setColorAt(1, QColor("#7550d8"));
        p.setBrush(dg); p.setPen(QPen(QColor("#e7d9ff"), 2)); p.drawRoundedRect(die, 13, 13);
        p.setPen(Qt::NoPen); p.setBrush(QColor("#28165f"));
        for (QPointF dot : {QPointF(96,57), QPointF(122,57), QPointF(109,70), QPointF(96,83), QPointF(122,83)})
            p.drawEllipse(dot, 3.8, 3.8);

        text(p, QRectF(150, 35, 500, 58), "Board Games", 43, QColor("#f2eaff"), Qt::AlignVCenter | Qt::AlignLeft);
        text(p, QRectF(153, 91, 470, 28), "PICK A GAME  •  PLAY  •  HAVE FUN", 14, QColor("#b9addf"), Qt::AlignVCenter | Qt::AlignLeft);
        text(p, QRectF(850, 53, 350, 34), "11 GAMES  ·  ONE PLACE", 15, QColor("#a99ad8"), Qt::AlignRight | Qt::AlignVCenter);

        for (int i = 0; i < 11; ++i) drawCard(p, i);

        QRectF play = playButton();
        const bool enabled = selected >= 0;
        QLinearGradient pg(play.topLeft(), play.bottomRight());
        pg.setColorAt(0, enabled ? QColor("#9860f2") : QColor("#51436f"));
        pg.setColorAt(1, enabled ? QColor("#6234c7") : QColor("#352c50"));
        p.setBrush(pg); p.setPen(QPen(enabled ? QColor("#d9c2ff") : QColor("#6e628a"), 2));
        p.drawRoundedRect(play, 29, 29);
        text(p, play, enabled ? "▶   Play Game" : "Select a game to continue", 23,
             enabled ? QColor("#ffffff") : QColor("#b4abc7"));
        text(p, QRectF(0, 675, 1280, 24), "Choose a card, then press Play Game", 13, QColor("#8f86b8"));
    }

    void mouseMoveEvent(QMouseEvent* e) override {
        QPointF pos = view().inverted().map(e->position());
        int next = -1;
        for (int i = 0; i < 11; ++i) if (card(i).contains(pos)) { next = i; break; }
        if (playButton().contains(pos)) next = 11;
        if (next != hover) { hover = next; setCursor(next < 0 ? Qt::ArrowCursor : Qt::PointingHandCursor); update(); }
    }
    void click(QPointF pos) override {
        for (int i = 0; i < 11; ++i) {
            if (card(i).contains(pos)) { selected = i; update(); return; }
        }
        if (playButton().contains(pos)) {
            if (selected >= 0 && play) play(selected);
        }
    }
public:
    Menu() : Canvas() {}
    std::function<void(int)> play;
};

template <class T, class B>
class Game : public Canvas {
    using P = bgf::Player<T>;
    Id id;
    std::function<std::shared_ptr<P>(int)> makeAI;
    std::function<void()> back;
    std::shared_ptr<B> board;
    std::shared_ptr<P> players[2];
    Setup cfg;
    int turn = 0, generation = 0, wins[2] = {0, 0};
    std::vector<std::vector<T>> before;
    QTimer timer;
    QElapsedTimer clock;
    bool party = false;
    bool over = false, busy = false;
    QString status;
    QPoint from{-1, -1};
    int pick = 0;                             // chosen number or letter
    const QRectF backBtn{40, 40, 150, 46}, newBtn{40, 100, 150, 46}, modeBtn{40, 160, 150, 46};
    void animate() { clock.restart(); timer.start(16); }

    void reset() {
        ++generation;
        board = std::make_shared<B>();
        T a, b;
        if constexpr (std::is_same_v<T, int>) { a = 1; b = 2; }
        else { a = id == SUS ? 'S' : id == Word ? '1' : 'X'; b = id == SUS ? 'U' : id == Word ? '2' : 'O'; }
        T s0 = cfg.second ? b : a, s1 = cfg.second ? a : b;
        players[0] = std::make_shared<P>(cfg.name[0].toStdString(), s0, bgf::PlayerType::HUMAN);
        if (cfg.mode == 1) players[1] = makeAI(s1);
        else if (cfg.mode == 2) players[1] = std::make_shared<bgf::RandomPlayer<T>>("Random", s1);
        else players[1] = std::make_shared<P>(cfg.name[1].toStdString(), s1, bgf::PlayerType::HUMAN);
        turn = id == Numerical && cfg.second ? 1 : 0;
        over = busy = party = false; from = {-1, -1};
        pick = id == Word ? 'A' : int(players[turn]->get_symbol());
        before = board->get_display_matrix();
        status = cfg.name[turn] + "'s turn";
        if (turn == 1 && cfg.mode) think();
        update();
    }
    bool apply(const bgf::Move<T>& m) {
        auto old = board->get_display_matrix();
        if (over || !board->update_board(m)) return false;
        before = old;
        P& me = *players[turn];
        P& other = *players[1 - turn];
        QString mine = cfg.name[turn], theirs = cfg.name[1 - turn];
        int winner = -1;
        over = true;
        if (board->is_win(me)) { winner = turn; status = mine + " wins!"; }
        else if (board->is_win(other) || board->is_lose(me)) { winner = 1 - turn; status = theirs + " wins!"; }
        else if (board->is_draw(me)) status = "It's a draw";
        else {
            over = false; turn = 1 - turn; status = theirs + "'s turn";
            if constexpr (std::is_same_v<T, int>) pick = players[turn]->get_symbol();
            if (turn == 1 && cfg.mode) think();
        }
        if (winner >= 0) { ++wins[winner]; party = true; }
        animate();
        update();
        return true;
    }
    void think() {   // AI works on a copy in another thread so the window never freezes
        busy = true;
        std::shared_ptr<bgf::Board<T>> copy = board->clone();
        auto ai = players[1];
        // If this line fails, use the board setter name from BoardGame_Framework.h
        ai->set_board_ptr(copy.get());
        int gen = generation;
        QPointer<QWidget> self(this);
        auto* worker = QThread::create([this, self, ai, copy, gen] {
            auto m = ai->choose_move();
            QMetaObject::invokeMethod(qApp, [this, self, gen, m] {
                if (!self || gen != generation) return;
                busy = false;
                if (m) apply(*m);
            }, Qt::QueuedConnection);
        });
        QObject::connect(worker, &QThread::finished, worker, &QObject::deleteLater);
        worker->start();
    }

    int rows() const { return int(board->get_display_matrix().size()); }
    int cols() const { return int(board->get_display_matrix()[0].size()); }
    QRectF cell(int r, int c) const {
        qreal s = qMin(500.0 / rows(), 700.0 / cols());
        return QRectF(640 - s * cols() / 2 + c * s, 110 + r * s, s, s).adjusted(4, 4, -4, -4);
    }
    bool blocked(int r, int c, int v) const { return v == '#' || (id == Diamond && !DiamondBoard::is_diamond_cell(r, c)); }
    static bool filled(int v) { return v != 0 && v != ' ' && v != '.' && v != '-'; }
    int choices() const { return id == Numerical ? 9 : id == Word ? 26 : 0; }
    QRectF chip(int i) const { qreal s = id == Word ? 44 : 58; return QRectF(640 - s * choices() / 2 + i * s, 655, s - 4, 50); }
    bool usable(int i) const {
        if (id != Numerical) return true;
        for (auto& row : board->get_display_matrix())
            for (auto v : row) if (int(v) == i + 1) return false;
        return (i + 1) % 2 == int(players[turn]->get_symbol()) % 2;
    }

    void draw(QPainter& p) override {
        const std::pair<QRectF, QString> buttons[] = {{backBtn, "← Menu"}, {newBtn, "New game"},
            {modeBtn, "Players"}};
        for (auto& [r, s] : buttons) {
            box(p, r, QColor(r.contains(mouse) ? "#8b45f5" : "#4a2bb0"), QColor("#2a1670"), QColor("#b794f6"), 23);
            text(p, r, s, 18);
        }
        text(p, QRectF(0, 10, 1280, 55), NAMES[id], 40, QColor("#e9dcff"));
        text(p, QRectF(0, 65, 1280, 35), busy ? "Thinking…" : status, 22, QColor(over ? "#ffd33d" : "#ffffff"));
        if constexpr (std::is_same_v<B, SUSBoard>)
            text(p, QRectF(1060, 120, 180, 90), QString("S: %1\nU: %2").arg(board->get_S_score()).arg(board->get_U_score()), 30);
        if constexpr (std::is_same_v<B, XO5x5Board>)
            text(p, QRectF(1040, 120, 220, 90), QString("X lines: %1\nO lines: %2").arg(board->count_three_in_a_row('X')).arg(board->count_three_in_a_row('O')), 26);
        for (int i = 0; i < 2; ++i) {   // name badges with session score
            QRectF badge(i ? 1040 : 40, 260, 200, 150);
            bool active = !over && turn == i;
            QColor badgeTone = id == Four
                ? (players[i]->get_symbol() == 'X' ? QColor("#e8323c") : QColor("#ffb020"))
                : (i ? QColor("#c2410c") : QColor("#1f6bff"));
            box(p, badge, badgeTone, QColor("#1c1050"), QColor(active ? "#ffd33d" : "#7d5cff"), 24, active ? 5 : 2);
            QString mark = id == Four ? QString()
                : id == Word ? "Aa"
                : id == Numerical ? (int(players[i]->get_symbol()) == 1 ? "Odd" : "Even")
                : QString(QChar(int(players[i]->get_symbol())));
            text(p, badge.adjusted(8, 8, -8, -100), p.fontMetrics().elidedText(cfg.name[i], Qt::ElideRight, 130), 22);
            if (id == Four) {
                // Four in a Row uses colored discs only; never print RED/YELLOW or X/O.
                QColor discColor = players[i]->get_symbol() == 'X' ? QColor("#e8323c") : QColor("#ffb020");
                disc(p, QPointF(badge.center().x(), badge.top() + 76), 19, discColor);
            } else {
                text(p, badge.adjusted(0, 45, 0, -45), mark, 40, QColor("#ffd33d"));
            }
            text(p, badge.adjusted(0, 105, 0, 0), QString("Wins: %1").arg(wins[i]), 18);
        }
        qreal pop = timer.isActive() ? qMin(1.0, clock.elapsed() / 160.0) : 1.0;
        auto m = board->get_display_matrix();
        for (int r = 0; r < rows(); ++r)
            for (int c = 0; c < cols(); ++c) {
                int v = int(m[r][c]);
                if (blocked(r, c, v)) continue;
                qreal k = v == int(before[r][c]) ? 1.0 : pop;
                QRectF q = cell(r, c);
                bool sel = from == QPoint(r, c);
                box(p, q, QColor(q.contains(mouse) ? "#4f6ae0" : "#2b45b8"), QColor("#24135c"), QColor(sel ? "#ffd33d" : "#7d5cff"), 14, sel ? 5 : 2);
                if (id == Four) disc(p, q.center() - QPointF(0, (1 - k) * (q.center().y() - 90)), q.width() * 0.4, QColor(v == 'X' ? "#e8323c" : v == 'O' ? "#ffb020" : "#130b38"));
                else if (filled(v))
                    text(p, q, id == Numerical ? QString::number(v) : QString(QChar(v)), qMax(1, int(q.height() * 0.6 * k)), QColor(v == 'O' || v == 'U' ? "#ffb020" : "#ffffff"));
            }
        for (int i = 0; i < choices(); ++i) {
            int value = id == Word ? 'A' + i : i + 1;
            box(p, chip(i), QColor(pick == value ? "#ffb020" : "#5b32c8"), QColor("#2a1670"), QColor("#b794f6"), 10);
            text(p, chip(i), id == Word ? QString(QChar(value)) : QString::number(value), 22, usable(i) ? QColor(Qt::white) : QColor("#66588f"));
        }
        if (party) {   // confetti
            qreal t = clock.elapsed() / 1000.0;
            for (int i = 0; i < 140; ++i) {
                QPointF at(i * 263 % 1280 + 25 * std::sin(t * 4 + i), -20 - i % 9 * 30 + t * (260 + i % 7 * 45));
                p.fillRect(QRectF(at, QSizeF(8, 13)), QColor::fromHsv(i * 47 % 360, 220, 255));
            }
        }
    }
    void click(QPointF pos) override {
        if (backBtn.contains(pos)) { ++generation; back(); return; }
        if (newBtn.contains(pos)) { reset(); return; }
        if (modeBtn.contains(pos)) {
            ++generation; busy = false;
            auto* screen = new SetupScreen(this, id, cfg);
            screen->setGeometry(rect());
            screen->finished = [this, screen](bool ok) {
                if (ok) { cfg = screen->cfg; wins[0] = wins[1] = 0; }
                screen->deleteLater();
                reset();
            };
            screen->show();
            return;
        }
        if (busy || over) return;
        for (int i = 0; i < choices(); ++i)
            if (chip(i).contains(pos) && usable(i)) { pick = id == Word ? 'A' + i : i + 1; return; }
        auto m = board->get_display_matrix();
        for (int r = 0; r < rows(); ++r)
            for (int c = 0; c < cols(); ++c) {
                int v = int(m[r][c]);
                bool hit = id == Four ? (pos.x() >= cell(r, c).left() && pos.x() <= cell(r, c).right() && pos.y() > 105 && pos.y() < 615)
                                      : cell(r, c).contains(pos);
                if (!hit || blocked(r, c, v)) continue;
                T sym = players[turn]->get_symbol();
                if (id == Numerical || id == Word) sym = T(pick);
                if (id != XO4) apply(bgf::Move<T>(r, c, sym));
                else if (v == int(sym)) from = {r, c};
                else if (from.x() >= 0 && apply(bgf::Move<T>(r, c, sym, from.x(), from.y()))) from = {-1, -1};
                return;
            }
    }
    void resizeEvent(QResizeEvent*) override {
        for (QObject* child : children())
            if (auto* screen = dynamic_cast<SetupScreen*>(child)) screen->setGeometry(rect());
    }
    void keyPressEvent(QKeyEvent* e) override {
        if (id == Word && e->key() >= Qt::Key_A && e->key() <= Qt::Key_Z) { pick = e->key(); update(); }
    }
public:
    Game(Id i, Setup c, std::function<std::shared_ptr<P>(int)> ai, std::function<void()> b) : Canvas(), id(i), makeAI(ai), back(b), cfg(c) {
        QObject::connect(&timer, &QTimer::timeout, this, [this] {
            if (clock.elapsed() > (party ? 2500 : 170)) { timer.stop(); party = false; }
            update();
        });
        setFocusPolicy(Qt::StrongFocus);
        reset();
    }
};

template <class B, class AI, class T = char>
QWidget* make(Id id, Setup cfg, std::function<void()> back) {
    return new Game<T, B>(id, cfg, [](int s) { return std::make_shared<AI>("AI", T(s)); }, back);
}

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QStackedWidget window;
    auto* menu = new Menu;
    window.addWidget(menu);
    menu->play = [&](int id) {
        auto* screen = new SetupScreen(&window, Id(id));
        window.addWidget(screen);
        window.setCurrentWidget(screen);
        screen->finished = [&window, screen, id](bool ok) {
        window.removeWidget(screen);
        screen->deleteLater();
        if (!ok) { window.setCurrentIndex(0); return; }
        Setup cfg = screen->cfg;
        auto back = [&window] {
            QWidget* game = window.currentWidget();
            window.setCurrentIndex(0);
            window.removeWidget(game);
            game->deleteLater();
        };
        QWidget* g = nullptr;
        switch (Id(id)) {
        case Four:      g = make<FourInARowBoard, FourInARowAI>(Four, cfg, back); break;
        case XO4:       g = make<XO4x4Board, FastAI<char>>(XO4, cfg, back); break;
        case Diamond:   g = make<DiamondBoard, DiamondAIPlayer>(Diamond, cfg, back); break;
        case Infinity:  g = make<Infinity_Game, FastAI<char>>(Infinity, cfg, back); break;
        case Memory:    g = make<MemoryBoard, FastAI<char>>(Memory, cfg, back); break;
        case Misere:    g = make<MisereBoard, FastAI<char>>(Misere, cfg, back); break;
        case Numerical: g = make<NumericalBoard, FastAI<int>, int>(Numerical, cfg, back); break;
        case Pyramid:   g = make<PyramidBoard, FastAI<char>>(Pyramid, cfg, back); break;
        case SUS:       g = make<SUSBoard, FastAI<char>>(SUS, cfg, back); break;
        case Word:      g = make<WordXOBoard, WordXOAIPlayer>(Word, cfg, back); break;
        case XO5:       g = make<XO5x5Board, XO5x5AIPlayer>(XO5, cfg, back); break;
        }
        window.addWidget(g);
        window.setCurrentWidget(g);
        g->setFocus();
        };
    };
    window.setWindowTitle("Board Games");
    window.setMinimumSize(960, 540);
    window.resize(1280, 720);
    window.show();
    return app.exec();
}
