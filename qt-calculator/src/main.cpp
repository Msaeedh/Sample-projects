#include "expression.hpp"
#include <QApplication>
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScreen>
#include <QShortcut>
#include <QStringList>
#include <QVBoxLayout>
#include <QWidget>
#include <algorithm>
#include <cmath>

namespace {
QString engineering(double value)
{
    if (value == 0) return QStringLiteral("0");
    int exponent = static_cast<int>(std::floor(std::log10(std::abs(value)) / 3)) * 3;
    // Keep the scaling factor finite for subnormal doubles.
    exponent = std::max(-306, exponent);
    double mantissa = value / std::pow(10.0, exponent);
    if (exponent == -306 && std::abs(mantissa) < 1)
        return QString::number(value, 'g', 12);
    QString output = QString::number(mantissa, 'g', 12);
    if (std::abs(output.toDouble()) >= 1000) {
        exponent += 3;
        output = QString::number(mantissa / 1000, 'g', 12);
    }
    if (exponent == 0) return output;
    return output + QStringLiteral("e") + (exponent > 0 ? QStringLiteral("+") : QString()) +
           QString::number(exponent);
}

class Calculator final : public QWidget {
public:
    Calculator()
    {
        setObjectName("calculator");
        setWindowTitle("Engineering Calculator");
        setMinimumWidth(425);
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(25, 23, 25, 22);
        layout->setSpacing(13);

        auto* heading = new QLabel("CALCULATOR");
        heading->setObjectName("eyebrow");
        layout->addWidget(heading);

        auto* switches = new QHBoxLayout;
        auto* group = new QButtonGroup(this);
        simple_ = modeButton("Simple", "simpleButton", switches, group);
        advanced_ = modeButton("Engineering", "engineeringButton", switches, group);
        simple_->setChecked(true);
        layout->addLayout(switches);

        auto* screen = new QFrame;
        screen->setObjectName("screen");
        auto* screenLayout = new QVBoxLayout(screen);
        screenLayout->setContentsMargins(15, 13, 15, 10);
        screenLayout->setSpacing(5);
        auto* screenLabel = new QLabel("EXPRESSION");
        screenLabel->setObjectName("eyebrow");
        screenLayout->addWidget(screenLabel);
        input_ = new QLineEdit;
        input_->setObjectName("expression");
        input_->setAccessibleName("Expression");
        input_->setMaxLength(512);
        input_->setPlaceholderText("e.g.  (12 + 6) / 3");
        input_->setClearButtonEnabled(true);
        screenLayout->addWidget(input_);
        result_ = new QLabel("0");
        result_->setObjectName("result");
        result_->setAccessibleName("Result");
        result_->setTextInteractionFlags(Qt::TextSelectableByMouse);
        result_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        screenLayout->addWidget(result_);
        layout->addWidget(screen);

        detail_ = new QLabel("Type an expression or use the keypad.");
        detail_->setMinimumHeight(28);
        detail_->setWordWrap(true);
        detail_->setObjectName("detail");
        layout->addWidget(detail_);

        panel_ = new QWidget;
        auto* extra = new QGridLayout(panel_);
        extra->setContentsMargins(0, 0, 0, 0);
        extra->setSpacing(6);
        for (int c = 0; c < 4; ++c) extra->setColumnStretch(c, 1);
        angles_ = new QComboBox;
        angles_->addItems({"Degrees", "Radians"});
        angles_->setAccessibleName("Trigonometry angle units");
        extra->addWidget(angles_, 0, 0, 1, 2);
        notation_ = new QCheckBox("ENG notation");
        notation_->setToolTip("Show powers of ten in multiples of three.");
        extra->addWidget(notation_, 0, 2, 1, 2);
        const QStringList advancedLabels{"sin", "cos", "tan", "√", "ln", "log₁₀", "exp", "abs", "π", "e", "xʸ", "×10ⁿ"};
        const QStringList advancedTokens{"sin(", "cos(", "tan(", "sqrt(", "ln(", "log10(", "exp(", "abs(", "pi", "e", "^", "e"};
        for (auto i = 0; i < advancedLabels.size(); ++i)
            putKey(extra, advancedLabels[i], advancedTokens[i], 1 + i / 4, i % 4, "function");
        panel_->hide();
        layout->addWidget(panel_);

        auto* keypad = new QGridLayout;
        keypad->setSpacing(6);
        for (int c = 0; c < 4; ++c) keypad->setColumnStretch(c, 1);
        const QStringList labels{"Clear", "(", ")", "⌫", "7", "8", "9", "÷", "4", "5", "6", "×", "1", "2", "3", "−", "0", ".", "=", "+"};
        const QStringList tokens{"", "(", ")", "", "7", "8", "9", "/", "4", "5", "6", "*", "1", "2", "3", "-", "0", ".", "", "+"};
        for (auto i = 0; i < labels.size(); ++i) {
            const bool op = i % 4 == 3 || i == 1 || i == 2;
            auto* key = putKey(keypad, labels[i], tokens[i], i / 4, i % 4,
                               i == 18 ? "equal" : (op || i == 0 ? "math" : "digit"));
            if (i == 0) connect(key, &QPushButton::clicked, this, [this] { clear(); });
            if (i == 3) {
                key->setAccessibleName("Backspace");
                connect(key, &QPushButton::clicked, this, [this] { input_->backspace(); input_->setFocus(); });
            }
            if (i == 18) {
                key->setObjectName("equals");
                key->setAccessibleName("Evaluate expression");
                connect(key, &QPushButton::clicked, this, [this] { calculate(); });
            }
        }
        layout->addLayout(keypad);

        auto* clearShortcut = new QShortcut(QKeySequence(Qt::Key_Escape), this);
        connect(clearShortcut, &QShortcut::activated, this, [this] { clear(); });
        connect(input_, &QLineEdit::returnPressed, this, [this] { calculate(); });
        connect(input_, &QLineEdit::textChanged, this, [this] {
            haveResult_ = false;
            result_->setText(QStringLiteral("0"));
            detail_->setText(QStringLiteral("Press Enter or = to calculate."));
        });
        connect(simple_, &QPushButton::clicked, this, [this] { selectMode(false); });
        connect(advanced_, &QPushButton::clicked, this, [this] { selectMode(true); });
        connect(notation_, &QCheckBox::toggled, this, [this] { displayValue(); });
        connect(angles_, &QComboBox::currentIndexChanged, this, [this] {
            if (haveResult_) calculate();
        });

        setStyleSheet(R"CSS(
            QWidget#calculator { background: #101725; color: #eef4fc; font-size: 15px; }
            QLabel#eyebrow { color: #9eb4d1; font-weight: 700; font-size: 13px; }
            QFrame#screen { background: #151f32; border: 1px solid #334661; border-radius: 12px; }
            QLineEdit#expression { background: #111a2b; color: #edf4ff; border: 1px solid #486182;
                border-radius: 6px; padding: 8px; selection-background-color: #5377b0; font-size: 17px; }
            QLabel#result { color: #9cebdc; font-size: 36px; font-weight: 650; min-height: 48px; }
            QLabel#detail { color: #afbdd2; font-size: 14px; }
            QPushButton { background: #1d2b42; color: #f0f5ff; border: 1px solid #394d69;
                border-radius: 7px; padding: 7px; min-height: 29px; font-size: 16px; }
            QPushButton:hover { background: #2b3d5a; border-color: #7394c5; }
            QPushButton:pressed { background: #334e6b; }
            QPushButton:focus, QLineEdit:focus, QComboBox:focus { border: 2px solid #9ec7ff; }
            QPushButton[role="mode"] { font-size: 14px; font-weight: 650; }
            QPushButton[role="mode"]:checked { background: #244c50; color: #c9fff4; border-color: #75c4bb; }
            QPushButton[role="math"] { background: #23344e; color: #d3e2f9; }
            QPushButton[role="function"] { background: #1d3344; color: #b7eeed; }
            QPushButton[role="equal"] { background: #9cebdc; color: #102a2a; font-weight: 700; }
            QPushButton[role="equal"]:hover { background: #c9fff4; }
            QCheckBox, QComboBox { color: #deebfd; font-size: 14px; }
            QCheckBox:focus { outline: 1px solid #9ec7ff; }
            QComboBox { background: #23344e; border: 1px solid #506888; border-radius: 6px;
                padding: 6px 10px; min-height: 20px; }
            QComboBox QAbstractItemView { background: #23344e; color: #deebfd; }
        )CSS");
        input_->setFocus();
    }

    bool smoke()
    {
        input_->setText("2+3*4");
        findChild<QPushButton*>("equals")->click();
        if (result_->text() != "14" || panel_->isVisible()) return false;
        advanced_->click();
        input_->setText("sin(30)+1000");
        findChild<QPushButton*>("equals")->click();
        if (result_->text() != "1000.5" || !panel_->isVisible()) return false;
        notation_->setChecked(true);
        if (result_->text() != "1.0005e+3") return false;
        angles_->setCurrentIndex(1);
        input_->setText("sin(pi/2)");
        findChild<QPushButton*>("equals")->click();
        if (result_->text() != "1") return false;
        input_->setText("2/0");
        findChild<QPushButton*>("equals")->click();
        if (result_->text() != "Error" || !detail_->text().contains("zero")) return false;
        simple_->click();
        return !panel_->isVisible();
    }

private:
    QPushButton* simple_ = nullptr;
    QPushButton* advanced_ = nullptr;
    QLineEdit* input_ = nullptr;
    QLabel* result_ = nullptr;
    QLabel* detail_ = nullptr;
    QWidget* panel_ = nullptr;
    QCheckBox* notation_ = nullptr;
    QComboBox* angles_ = nullptr;
    bool haveResult_ = false;
    double value_ = 0;

    static QPushButton* modeButton(const QString& text, const char* id, QHBoxLayout* row,
                                   QButtonGroup* group)
    {
        auto* button = new QPushButton(text);
        button->setObjectName(id);
        button->setProperty("role", "mode");
        button->setCheckable(true);
        group->addButton(button);
        row->addWidget(button, 1);
        return button;
    }

    QPushButton* putKey(QGridLayout* grid, const QString& text, const QString& token,
                       int row, int column, const char* role)
    {
        auto* button = new QPushButton(text);
        button->setProperty("role", role);
        grid->addWidget(button, row, column);
        if (!token.isEmpty()) connect(button, &QPushButton::clicked, this, [this, token] {
            input_->insert(token);
            input_->setFocus();
        });
        return button;
    }

    void selectMode(bool advanced)
    {
        panel_->setVisible(advanced);
        if (advanced && windowHandle() && screen()->availableGeometry().height() >= sizeHint().height())
            resize(width(), sizeHint().height());
        else if (!advanced && windowHandle())
            resize(width(), sizeHint().height());
        displayValue();
        input_->setFocus();
    }

    void clear()
    {
        input_->clear();
        haveResult_ = false;
        result_->setText("0");
        detail_->setText("Type an expression or use the keypad.");
        input_->setFocus();
    }

    void displayValue()
    {
        if (!haveResult_) return;
        result_->setText(advanced_->isChecked() && notation_->isChecked()
                             ? engineering(value_)
                             : QString::number(value_, 'g', 12));
    }

    void calculate()
    {
        QString text = input_->text().trimmed().toLower();
        text.replace(QStringLiteral("×"), QStringLiteral("*"));
        text.replace(QStringLiteral("÷"), QStringLiteral("/"));
        text.replace(QStringLiteral("−"), QStringLiteral("-"));
        text.replace(QStringLiteral("π"), QStringLiteral("pi"));
        const auto evaluated = calc::evaluate(text.toStdString(),
            angles_->currentIndex() == 0 ? calc::Angle::degrees : calc::Angle::radians);
        haveResult_ = static_cast<bool>(evaluated);
        if (!evaluated) {
            result_->setText("Error");
            detail_->setText(QString::fromStdString(evaluated.error));
            return;
        }
        value_ = evaluated.value;
        displayValue();
        detail_->setText("Result ready. Edit the expression to calculate again.");
    }
};
}

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    Calculator window;
    window.show();
    if (app.arguments().contains("--smoke")) {
        QCoreApplication::processEvents();
        return window.smoke() ? 0 : 1;
    }
    const int capture = app.arguments().indexOf("--capture");
    if (capture >= 0 && capture + 1 < app.arguments().size()) {
        window.findChild<QPushButton*>("engineeringButton")->click();
        window.findChild<QLineEdit*>("expression")->setText("sqrt(144) + sin(30)");
        window.findChild<QPushButton*>("equals")->click();
        QCoreApplication::processEvents();
        return window.grab().save(app.arguments().at(capture + 1)) ? 0 : 1;
    }
    return app.exec();
}
