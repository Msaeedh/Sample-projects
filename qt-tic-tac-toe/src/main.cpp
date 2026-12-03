#include "game.hpp"

#include <QApplication>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSizePolicy>
#include <QStyle>
#include <QTimer>
#include <QVariant>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <array>

namespace {

class Window final : public QWidget {
public:
    Window() {
        setWindowTitle("Tic-Tac-Toe");
        setMinimumSize(360, 545);
        resize(440, 645);
        setObjectName("window");

        auto* page = new QVBoxLayout(this);
        page->setContentsMargins(25, 24, 25, 24);
        page->setSpacing(13);

        auto* category = new QLabel("LOCAL TWO-PLAYER");
        category->setObjectName("category");
        page->addWidget(category);
        auto* title = new QLabel("Tic-Tac-Toe");
        title->setObjectName("title");
        page->addWidget(title);

        auto* scoreRow = new QHBoxLayout;
        scoreRow->setSpacing(8);
        const std::array<QString, 3> labels{{"X WINS", "DRAWS", "O WINS"}};
        for (std::size_t i = 0; i < labels.size(); ++i) {
            auto* card = new QFrame;
            card->setObjectName("scoreCard");
            auto* column = new QVBoxLayout(card);
            column->setContentsMargins(8, 8, 8, 8);
            column->setSpacing(2);
            auto* caption = new QLabel(labels[i]);
            caption->setObjectName("caption");
            caption->setAlignment(Qt::AlignCenter);
            column->addWidget(caption);
            scoreLabels_[i] = new QLabel("0");
            scoreLabels_[i]->setAlignment(Qt::AlignCenter);
            scoreLabels_[i]->setObjectName(i == 0 ? "scoreX" : i == 2 ? "scoreO" : "scoreDraw");
            column->addWidget(scoreLabels_[i]);
            scoreRow->addWidget(card, 1);
        }
        page->addLayout(scoreRow);

        status_ = new QLabel;
        status_->setObjectName("status");
        status_->setAlignment(Qt::AlignCenter);
        page->addWidget(status_);

        auto* board = new QGridLayout;
        board->setSpacing(7);
        for (int i = 0; i < 9; ++i) {
            auto* tile = new QPushButton;
            tile->setObjectName("tile");
            tile->setProperty("mark", "empty");
            tile->setMinimumSize(84, 68);
            tile->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
            board->addWidget(tile, i / 3, i % 3);
            tiles_[i] = tile;
            connect(tile, &QPushButton::clicked, this, [this, i] { play(i); });
        }
        page->addLayout(board, 1);

        auto* actions = new QHBoxLayout;
        actions->setSpacing(8);
        newRound_ = new QPushButton("New round");
        newRound_->setObjectName("newRound");
        clearScores_ = new QPushButton("Clear scores");
        actions->addWidget(newRound_, 1);
        actions->addWidget(clearScores_, 1);
        page->addLayout(actions);
        connect(newRound_, &QPushButton::clicked, this, [this] { startRound(); });
        connect(clearScores_, &QPushButton::clicked, this, [this] {
            scores_.fill(0);
            startRound();
        });

        setStyleSheet(R"(
            QWidget#window { background: #101724; }
            QLabel { color: #e8f0fc; }
            QLabel#category { color: #9ab2cf; font-size: 12px; font-weight: 700; }
            QLabel#title { font-size: 36px; font-weight: 750; color: #f5f8ff; }
            QLabel#caption { color: #b6c6df; font-size: 12px; font-weight: 700; }
            QLabel#scoreX, QLabel#scoreO, QLabel#scoreDraw { font-size: 22px; font-weight: 750; }
            QLabel#scoreX { color: #79eacf; }
            QLabel#scoreO { color: #fbb6e3; }
            QFrame#scoreCard, QLabel#status { background: #182337; border: 1px solid #354865; border-radius: 9px; }
            QLabel#status { padding: 8px; font-size: 16px; font-weight: 700; }
            QPushButton { background: #202f47; color: #eff5ff; border: 2px solid #3b506f; border-radius: 10px; padding: 8px; font-size: 14px; font-weight: 700; }
            QPushButton:hover { background: #293d5d; }
            QPushButton:focus { border-color: #e4efff; }
            QPushButton#newRound { color: #0e2927; background: #79eacf; border-color: #79eacf; }
            QPushButton#newRound:hover { background: #a3f4df; }
            QPushButton#newRound:focus { border-color: #ffffff; }
            QPushButton#tile { font-size: 38px; font-weight: 750; }
            QPushButton#tile[mark="X"] { color: #79eacf; }
            QPushButton#tile[mark="O"] { color: #fbb6e3; }
            QPushButton#tile[winning="true"] { background: #334860; border-color: #dceaff; }
            QPushButton#tile:disabled { background: #19263a; }
            QPushButton#tile[winning="true"]:disabled { background: #334860; }
        )");

        render();
        tiles_[0]->setFocus();
    }

    bool smokeTest() {
        tiles_[0]->click();
        if (tiles_[0]->text() != "X" || status_->text() != "O to move")
            return false;
        tiles_[0]->click();
        for (int tile : {3, 1, 4, 2}) tiles_[tile]->click();
        if (status_->text() != "X wins this round" || !tiles_[0]->property("winning").toBool()
            || tiles_[8]->isEnabled() || scoreLabels_[0]->text() != "1")
            return false;
        newRound_->click();
        if (!tiles_[0]->text().isEmpty() || !tiles_[8]->isEnabled()
            || status_->text() != "X to move" || scoreLabels_[0]->text() != "1")
            return false;
        clearScores_->click();
        return scoreLabels_[0]->text() == "0";
    }

private:
    void play(int tile) {
        if (!game_.play(tile))
            return;
        const auto state = game_.state();
        if (state == ttt::State::XWon) ++scores_[0];
        if (state == ttt::State::Draw) ++scores_[1];
        if (state == ttt::State::OWon) ++scores_[2];
        render();
        if (state != ttt::State::Playing) {
            newRound_->setFocus();
        } else {
            for (int offset = 1; offset <= 9; ++offset) {
                auto* next = tiles_[(tile + offset) % 9];
                if (next->isEnabled()) {
                    next->setFocus();
                    break;
                }
            }
        }
    }

    void startRound() {
        game_.reset();
        render();
        tiles_[0]->setFocus();
    }

    void render() {
        const auto state = game_.state();
        if (state == ttt::State::XWon) status_->setText("X wins this round");
        else if (state == ttt::State::OWon) status_->setText("O wins this round");
        else if (state == ttt::State::Draw) status_->setText("Draw");
        else status_->setText(game_.current() == ttt::Mark::X ? "X to move" : "O to move");
        const auto& winning = game_.winningTiles();
        for (int i = 0; i < 9; ++i) {
            const auto mark = game_.cells()[i];
            const bool open = mark == ttt::Mark::Empty;
            const QString text = open ? QString{} : mark == ttt::Mark::X ? "X" : "O";
            auto* tile = tiles_[i];
            tile->setText(text);
            tile->setAccessibleName(QString("Row %1, column %2: %3")
                                        .arg(i / 3 + 1).arg(i % 3 + 1)
                                        .arg(open ? QString("empty") : text));
            tile->setProperty("mark", open ? QString("empty") : text);
            tile->setProperty("winning", std::find(winning.begin(), winning.end(), i) != winning.end());
            tile->setEnabled(open && state == ttt::State::Playing);
            tile->style()->unpolish(tile);
            tile->style()->polish(tile);
            tile->update();
        }
        for (std::size_t i = 0; i < scores_.size(); ++i)
            scoreLabels_[i]->setText(QString::number(scores_[i]));
    }

    ttt::Game game_;
    std::array<QPushButton*, 9> tiles_{};
    std::array<QLabel*, 3> scoreLabels_{};
    std::array<int, 3> scores_{};
    QLabel* status_ = nullptr;
    QPushButton* newRound_ = nullptr;
    QPushButton* clearScores_ = nullptr;
};

} // namespace

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    Window window;
    window.show();
    if (app.arguments().contains("--smoke"))
        QTimer::singleShot(0, &window, [&app, &window] { app.exit(window.smokeTest() ? 0 : 1); });
    return app.exec();
}
