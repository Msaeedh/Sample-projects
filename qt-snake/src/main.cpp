#include "game.hpp"

#include <QApplication>
#include <QFrame>
#include <QHBoxLayout>
#include <QImage>
#include <QKeySequence>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QShortcut>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <functional>
#include <initializer_list>

using snake::Cell;
using snake::Direction;
using snake::Game;
using snake::State;

class Board final : public QWidget {
public:
    explicit Board(const Game& game, QWidget* parent = nullptr)
        : QWidget(parent), game_(game) {
        setMinimumSize(320, 236);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        setAccessibleName(QStringLiteral("Snake board"));
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const qreal size = std::min((width() - 24.) / Game::columns, (height() - 24.) / Game::rows);
        const QRectF field((width() - size * Game::columns) / 2,
                           (height() - size * Game::rows) / 2,
                           size * Game::columns, size * Game::rows);
        p.setPen(QPen(QColor("#263b38"), 1));
        p.setBrush(QColor("#101b1a"));
        p.drawRoundedRect(field.adjusted(-5, -5, 5, 5), 10, 10);

        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#263734"));
        for (int y = 0; y < Game::rows; ++y)
            for (int x = 0; x < Game::columns; ++x)
                p.drawEllipse(QPointF(field.x() + (x + .5) * size,
                                      field.y() + (y + .5) * size), 1.15, 1.15);

        const auto square = [&](Cell c) {
            return QRectF(field.x() + c.x * size + 1.3, field.y() + c.y * size + 1.3,
                          size - 2.6, size - 2.6);
        };
        if (game_.food()) {
            const auto r = square(*game_.food());
            p.setBrush(QColor("#ffb484"));
            p.drawEllipse(r.center(), r.width() * .35, r.height() * .35);
        }

        bool head = true;
        for (const Cell c : game_.body()) {
            const auto r = square(c);
            p.setBrush(QColor(head ? "#e1ffa6" : "#71c899"));
            p.drawRoundedRect(r, size * .20, size * .20);
            if (head) {
                p.setBrush(QColor("#284035"));
                p.drawEllipse(r.center(), std::max(1., size * .095), std::max(1., size * .095));
            }
            head = false;
        }

        switch (game_.state()) {
        case State::Ready: overlay(p, field, "Ready to play", "Press Space or a direction key"); break;
        case State::Paused: overlay(p, field, "Paused", "Press Space to resume"); break;
        case State::Lost: overlay(p, field, "Run over", "Press R to play again"); break;
        case State::Won: overlay(p, field, "Board cleared!", "Press R to play again"); break;
        case State::Running: break;
        }
    }

private:
    static void overlay(QPainter& painter, const QRectF& field,
                        const QString& heading, const QString& line) {
        const qreal width = std::min(300., field.width() - 20.);
        const auto center = field.center();
        const QRectF plate(center.x() - width / 2, center.y() - 48, width, 96);
        painter.setBrush(QColor(13, 26, 23, 244));
        painter.setPen(QPen(QColor("#55766c"), 1));
        painter.drawRoundedRect(plate, 12, 12);
        QFont font = painter.font();
        font.setPixelSize(23);
        font.setBold(true);
        painter.setFont(font);
        painter.setPen(QColor("#eaf5e9"));
        painter.drawText(plate.adjusted(8, 10, -8, -46), Qt::AlignCenter, heading);
        font.setBold(false);
        font.setPixelSize(14);
        painter.setFont(font);
        painter.setPen(QColor("#b8cfc0"));
        painter.drawText(plate.adjusted(8, 48, -8, -10), Qt::AlignCenter, line);
    }

    const Game& game_;
};

class Window final : public QWidget {
public:
    Window() {
        setWindowTitle(QStringLiteral("Snake"));
        resize(690, 590);

        auto* stack = new QVBoxLayout(this);
        stack->setContentsMargins(26, 22, 26, 20);
        stack->setSpacing(12);
        auto* bar = new QHBoxLayout;
        auto* name = new QVBoxLayout;
        auto* kicker = new QLabel(QStringLiteral("GRID ARCADE"), this);
        kicker->setObjectName("kicker");
        auto* heading = new QLabel(QStringLiteral("Snake"), this);
        heading->setObjectName("heading");
        name->setSpacing(0);
        name->addWidget(kicker);
        name->addWidget(heading);
        bar->addLayout(name);
        bar->addStretch();
        bar->addWidget(stat(QStringLiteral("SCORE"), score_));
        bar->addWidget(stat(QStringLiteral("BEST"), best_));
        stack->addLayout(bar);

        board_ = new Board(game_, this);
        stack->addWidget(board_, 1);

        auto* controls = new QHBoxLayout;
        status_ = new QLabel(this);
        status_->setObjectName("status");
        controls->addWidget(status_);
        controls->addStretch();
        start_ = new QPushButton(this);
        start_->setObjectName("primary");
        auto* restart = new QPushButton(QStringLiteral("Restart"), this);
        controls->addWidget(restart);
        controls->addWidget(start_);
        stack->addLayout(controls);

        auto* tip = new QLabel(QStringLiteral("Arrow keys or WASD to steer · Space to pause · R to restart"),
                               this);
        tip->setObjectName("tip");
        tip->setWordWrap(true);
        stack->addWidget(tip);

        connect(start_, &QPushButton::clicked, this, [this] { toggle(); });
        connect(restart, &QPushButton::clicked, this, [this] { newRun(); });

        bind({Qt::Key_Up, Qt::Key_W}, [this] { steer(Direction::Up); });
        bind({Qt::Key_Down, Qt::Key_S}, [this] { steer(Direction::Down); });
        bind({Qt::Key_Left, Qt::Key_A}, [this] { steer(Direction::Left); });
        bind({Qt::Key_Right, Qt::Key_D}, [this] { steer(Direction::Right); });
        bind({Qt::Key_Space}, [this] { toggle(); });
        bind({Qt::Key_R}, [this] { newRun(); });

        connect(&timer_, &QTimer::timeout, this, [this] { advance(); });
        refresh();
    }

    bool smokeTest() {
        start_->click();
        const auto previous = game_.body().front();
        advance();
        board_->repaint();
        const bool moved = game_.body().front() != previous && game_.state() == State::Running;
        const QImage frame = grab().toImage();
        const QString snapshot = qEnvironmentVariable("SNAKE_SMOKE_SCREENSHOT");
        const bool captured = snapshot.isEmpty() || frame.save(snapshot);
        const bool playing = status_->text() == QStringLiteral("In play");
        start_->click();
        const auto pausedAt = game_.body().front();
        advance();
        return moved && playing && !frame.isNull() && captured &&
               game_.state() == State::Paused && game_.body().front() == pausedAt;
    }

private:
    QWidget* stat(const QString& caption, QLabel*& value) {
        auto* tile = new QFrame(this);
        tile->setObjectName("tile");
        tile->setMinimumWidth(75);
        auto* layout = new QVBoxLayout(tile);
        layout->setContentsMargins(13, 6, 13, 7);
        layout->setSpacing(0);
        auto* label = new QLabel(caption, tile);
        label->setObjectName("caption");
        label->setAlignment(Qt::AlignCenter);
        value = new QLabel(tile);
        value->setObjectName("number");
        value->setAlignment(Qt::AlignCenter);
        layout->addWidget(label);
        layout->addWidget(value);
        return tile;
    }

    void bind(std::initializer_list<int> keys, const std::function<void()>& fn) {
        for (const int key : keys) {
            auto* shortcut = new QShortcut(QKeySequence(key), this);
            shortcut->setAutoRepeat(false);
            connect(shortcut, &QShortcut::activated, this, fn);
        }
    }

    void toggle() {
        if (game_.state() == State::Lost || game_.state() == State::Won)
            game_.reset();
        game_.togglePause();
        refresh();
    }

    void newRun() {
        game_.reset();
        game_.togglePause();
        refresh();
    }

    void steer(Direction direction) {
        game_.turn(direction);
        refresh();
    }

    void advance() {
        game_.step();
        bestScore_ = std::max(bestScore_, game_.score());
        refresh();
    }

    void refresh() {
        const auto state = game_.state();
        const int interval = std::max(62, 148 - game_.score() * 5);
        if (state == State::Running) {
            if (!timer_.isActive() || timer_.interval() != interval)
                timer_.start(interval);
        } else {
            timer_.stop();
        }
        score_->setText(QString::number(game_.score()));
        best_->setText(QString::number(bestScore_));
        switch (state) {
        case State::Ready: status_->setText("Ready"); start_->setText("Start"); break;
        case State::Running: status_->setText("In play"); start_->setText("Pause"); break;
        case State::Paused: status_->setText("Paused"); start_->setText("Resume"); break;
        case State::Lost: status_->setText("Run over"); start_->setText("Play again"); break;
        case State::Won: status_->setText("You win"); start_->setText("Play again"); break;
        }
        board_->update();
    }

    Game game_;
    QTimer timer_;
    Board* board_{};
    QLabel* score_{};
    QLabel* best_{};
    QLabel* status_{};
    QPushButton* start_{};
    int bestScore_{};
};

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    app.setStyle(QStringLiteral("Fusion"));
    app.setStyleSheet(QStringLiteral(R"(
        QWidget { background: #101715; color: #e6f0e9; font-size: 15px; }
        QLabel#heading { font-size: 42px; font-weight: 800; color: #eff8ef; }
        QLabel#kicker, QLabel#status { font-size: 13px; font-weight: 700; color: #d7f99f; }
        QLabel#tip { font-size: 13px; color: #b7c8be; }
        QFrame#tile { background: #202c27; border: 1px solid #3c5044; border-radius: 9px; }
        QFrame#tile QLabel { background: transparent; }
        QLabel#caption { font-size: 12px; font-weight: 700; color: #c0d0c4; }
        QLabel#number { font-size: 24px; font-weight: 750; color: #eff8ef; }
        QPushButton { background: #26352c; color: #e8f4eb; font-weight: 700;
                      border: 1px solid #507060; border-radius: 7px; padding: 8px 18px; }
        QPushButton:hover { background: #354d40; }
        QPushButton:focus { border: 1px solid #e4ffa6; }
        QPushButton#primary { background: #d9ffa0; color: #1a2a19; border-color: #d9ffa0; }
        QPushButton#primary:hover { background: #edfbcf; }
        QPushButton#primary:focus { border: 2px solid #6fa260; padding: 7px 17px; }
    )"));
    Window window;
    window.show();
    if (app.arguments().contains(QStringLiteral("--smoke"))) {
        app.processEvents();
        return window.smokeTest() ? 0 : 1;
    }
    return app.exec();
}
