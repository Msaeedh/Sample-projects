#include "board.hpp"

#include <QApplication>
#include <QElapsedTimer>
#include <QFrame>
#include <QGridLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

#include <functional>

namespace {

class Tile final : public QPushButton {
public:
    using QPushButton::QPushButton;
    std::function<void()> flagRequested;
protected:
    void mousePressEvent(QMouseEvent* event) override {
        if (event->button() == Qt::RightButton) {
            if (flagRequested) flagRequested();
            event->accept();
        } else QPushButton::mousePressEvent(event);
    }
    void keyPressEvent(QKeyEvent* event) override {
        if (event->key() == Qt::Key_F) {
            if (!event->isAutoRepeat() && flagRequested) flagRequested();
            event->accept();
        } else QPushButton::keyPressEvent(event);
    }
};

class Game final : public QWidget {
public:
    explicit Game(bool deterministic = false) : board_(deterministic ? 11U : std::random_device{}()) {
        setObjectName("window");
        setWindowTitle("Minesweeper");
        setMinimumSize(495, 655);
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(26, 22, 26, 22);
        layout->setSpacing(13);

        auto* kicker = new QLabel(QStringLiteral("LOGIC GAMES  /  CLASSIC"));
        kicker->setObjectName("kicker");
        layout->addWidget(kicker);
        auto* title = new QLabel(QStringLiteral("Minesweeper"));
        title->setObjectName("title");
        layout->addWidget(title);

        auto* hud = new QHBoxLayout;
        hud->setSpacing(10);
        hud->addWidget(stat(QStringLiteral("FLAGS LEFT"), flags_), 1);
        hud->addWidget(stat(QStringLiteral("TIME"), time_), 1);
        restart_ = new QPushButton(QStringLiteral("New round"));
        restart_->setObjectName("restart");
        restart_->setMinimumSize(105, 50);
        hud->addWidget(restart_);
        layout->addLayout(hud);
        connect(restart_, &QPushButton::clicked, this, [this] { reset(); });

        auto* field = new QFrame;
        field->setObjectName("field");
        auto* grid = new QGridLayout(field);
        grid->setContentsMargins(9, 9, 9, 9);
        grid->setSpacing(4);
        for (int i = 0; i < Board::total; ++i) {
            auto* tile = new Tile;
            tile->setObjectName(QString("tile%1").arg(i));
            tile->setMinimumSize(39, 39);
            tile->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
            grid->addWidget(tile, i / Board::side, i % Board::side);
            tiles_[i] = tile;
            connect(tile, &QPushButton::clicked, this, [this, i] { reveal(i); });
            tile->flagRequested = [this, i] {
                if (board_.toggleFlag(i)) sync();
            };
        }
        layout->addWidget(field, 1);

        status_ = new QLabel;
        status_->setObjectName("status");
        status_->setWordWrap(true);
        layout->addWidget(status_);
        auto* hint = new QLabel(QStringLiteral("Click to reveal. Right-click or press F to flag."));
        hint->setObjectName("hint");
        hint->setWordWrap(true);
        layout->addWidget(hint);
        connect(&timer_, &QTimer::timeout, this, [this] { updateClock(); });
        timer_.setInterval(200);

        setStyleSheet(QStringLiteral(R"(
            QWidget#window { background: #10191e; color: #e8f4f3; font-family: "Segoe UI"; }
            QLabel { color: #e8f4f3; font-size: 15px; }
            QLabel#kicker, QLabel#label { color: #7fd8bb; font-size: 11px; font-weight: 700; }
            QLabel#title { font-size: 37px; font-weight: 750; }
            QLabel#score { font-size: 18px; font-weight: 700; }
            QLabel#status { color: #d3efe5; font-weight: 650; }
            QLabel#hint { color: #a4b9bf; font-size: 13px; }
            QFrame#field { background: #0c1519; border: 1px solid #30434a; border-radius: 12px; }
            QFrame#stat { background: #18262d; border: 1px solid #334951; border-radius: 8px; }
            QPushButton#restart { background: #9de0c4; color: #10251e; border: 2px solid #9de0c4;
                border-radius: 8px; font-size: 14px; font-weight: 700; padding: 6px 12px; }
            QPushButton#restart:hover { background: #b7f4da; border-color: #b7f4da; }
            QPushButton#restart:focus { border-color: #fff; }
        )"));
        sync();
    }

    bool smokeTest() {
        if (board_.state() != Board::State::Ready || tiles_[40]->text() != QString()) return false;
        QKeyEvent mark(QEvent::KeyPress, Qt::Key_F, Qt::NoModifier);
        QApplication::sendEvent(tiles_[40], &mark);
        if (!board_.cell(40).flagged || tiles_[40]->text() != QStringLiteral("⚑")) return false;
        tiles_[40]->click();
        if (board_.state() != Board::State::Ready) return false;
        QKeyEvent unmark(QEvent::KeyPress, Qt::Key_F, Qt::NoModifier);
        QApplication::sendEvent(tiles_[40], &unmark);
        tiles_[40]->click();
        if (board_.state() != Board::State::Playing || !board_.cell(40).revealed ||
            board_.cell(40).mine || board_.revealed() < 9 || !timer_.isActive()) return false;
        restart_->click();
        return board_.state() == Board::State::Ready && !timer_.isActive() && flags_->text() == QStringLiteral("10");
    }

private:
    static QFrame* stat(const QString& caption, QLabel*& value) {
        auto* frame = new QFrame;
        frame->setObjectName("stat");
        auto* box = new QVBoxLayout(frame);
        box->setContentsMargins(11, 6, 11, 6);
        box->setSpacing(1);
        auto* label = new QLabel(caption);
        label->setObjectName("label");
        value = new QLabel;
        value->setObjectName("score");
        box->addWidget(label);
        box->addWidget(value);
        return frame;
    }

    void reset() {
        board_.reset();
        timer_.stop();
        elapsed_.invalidate();
        sync();
    }

    void reveal(int index) {
        const bool first = board_.state() == Board::State::Ready;
        if (!board_.reveal(index)) return;
        if (first) { elapsed_.start(); timer_.start(); }
        if (board_.finished()) timer_.stop();
        sync();
    }

    void updateClock() {
        const int seconds = elapsed_.isValid() ? int(elapsed_.elapsed() / 1000) : 0;
        time_->setText(QStringLiteral("%1:%2")
            .arg(seconds / 60, 2, 10, QLatin1Char('0')).arg(seconds % 60, 2, 10, QLatin1Char('0')));
    }

    void sync() {
        flags_->setText(QString::number(Board::mineCount - board_.flags()));
        updateClock();
        switch (board_.state()) {
        case Board::State::Ready: status_->setText(QStringLiteral("First move is safe. Pick a tile.")); break;
        case Board::State::Playing: status_->setText(QStringLiteral("%1 of %2 safe tiles cleared")
            .arg(board_.revealed()).arg(Board::total - Board::mineCount)); break;
        case Board::State::Won: status_->setText(QStringLiteral("Board cleared. You win!")); break;
        case Board::State::Lost: status_->setText(QStringLiteral("Mine hit. Start a new round to try again.")); break;
        }

        static constexpr const char* numberColors[]{"#C9DCDD", "#7CD9FF", "#98E8AC", "#FFB58A",
            "#C2ABFF", "#FFAEA8", "#86DED9", "#F8DF99", "#E0E7EE"};
        for (int i = 0; i < Board::total; ++i) {
            auto* tile = tiles_[i];
            const auto& cell = board_.cell(i);
            const bool showMine = cell.mine && board_.finished();
            QString bg("#23363f"), border("#3d535c"), fg("#e1f4ee"), state("Hidden"), label;
            if (showMine) {
                bg = i == board_.hit() ? "#843b42" : "#462d33";
                border = i == board_.hit() ? "#ff9d9a" : "#7c4c54";
                fg = "#ffd0c9";
                label = QStringLiteral("●");
                state = QStringLiteral("Mine");
            } else if (cell.flagged) {
                bg = "#37564c";
                fg = "#b8f5d6";
                label = QStringLiteral("⚑");
                state = QStringLiteral("Flagged");
            } else if (cell.revealed) {
                bg = "#111f26";
                border = "#263b44";
                fg = QString::fromLatin1(numberColors[cell.neighbors]);
                state = cell.neighbors ? QStringLiteral("%1 neighboring mines").arg(cell.neighbors) : QStringLiteral("Clear");
                if (cell.neighbors) label = QString::number(cell.neighbors);
            }
            tile->setText(label);
            tile->setAccessibleName(QStringLiteral("Row %1, column %2: %3")
                .arg(i / Board::side + 1).arg(i % Board::side + 1).arg(state));
            tile->setStyleSheet(QStringLiteral(
                "QPushButton { background: %1; color: %2; border: 1px solid %3; border-radius: 5px;"
                "font: 700 17px 'Segoe UI'; } QPushButton:hover { border: 1px solid #87cbbd; }"
                " QPushButton:focus { border: 2px solid #c1e9e1; }").arg(bg, fg, border));
        }
    }

    Board board_;
    std::array<Tile*, Board::total> tiles_{};
    QLabel *flags_{}, *time_{}, *status_{};
    QPushButton* restart_{};
    QElapsedTimer elapsed_;
    QTimer timer_;
};

} // namespace

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    const bool smoke = app.arguments().contains(QStringLiteral("--smoke"));
    Game game(smoke);
    game.show();
    if (smoke) {
        app.processEvents();
        return game.smokeTest() ? 0 : 1;
    }
    return app.exec();
}
