#include "expression.hpp"
#include <charconv>
#include <cmath>
#include <stdexcept>
#include <system_error>

namespace calc {
namespace {
constexpr double pi = 3.14159265358979323846;
constexpr double e = 2.71828182845904523536;
bool digit(char c) { return c >= '0' && c <= '9'; }
bool letter(char c) { return c >= 'a' && c <= 'z'; }
[[noreturn]] void fail(const char* message) { throw std::runtime_error(message); }
double checked(double result)
{
    if (!std::isfinite(result)) fail("Result is outside the real number range.");
    return result;
}

class Parser {
public:
    Parser(std::string_view input, Angle units) : input_(input), units_(units) {}
    double run()
    {
        const double value = sum();
        skip();
        if (pos_ != input_.size()) fail("Unexpected input. Check operators and parentheses.");
        return value;
    }

private:
    std::string_view input_;
    Angle units_;
    std::size_t pos_ = 0;
    unsigned depth_ = 0;

    // Bounds nested parentheses and right-associative powers, even for pasted input.
    struct Depth {
        unsigned& value;
        explicit Depth(unsigned& v) : value(v) { if (++value > 64) fail("Expression is nested too deeply."); }
        ~Depth() { --value; }
    };

    char peek() const { return pos_ < input_.size() ? input_[pos_] : '\0'; }
    void skip() { while (peek() == ' ' || peek() == '\t') ++pos_; }
    bool take(char token)
    {
        skip();
        if (peek() != token) return false;
        ++pos_;
        return true;
    }

    double sum()
    {
        double x = product();
        for (;;) {
            if (take('+')) x = checked(x + product());
            else if (take('-')) x = checked(x - product());
            else return x;
        }
    }

    double product()
    {
        double x = unary();
        for (;;) {
            if (take('*')) x = checked(x * unary());
            else if (take('/')) {
                const double y = unary();
                if (y == 0) fail("Cannot divide by zero.");
                x = checked(x / y);
            } else return x;
        }
    }

    double unary()
    {
        Depth guard(depth_);
        if (take('+')) return unary();
        if (take('-')) return -unary();
        const double base = atom();
        if (!take('^')) return base;
        const double exponent = unary();
        if (base == 0 && exponent < 0) fail("Zero cannot have a negative exponent.");
        if (base < 0 && std::trunc(exponent) != exponent) fail("That power is not a real number.");
        return checked(std::pow(base, exponent));
    }

    double number()
    {
        const std::size_t begin = pos_;
        while (digit(peek())) ++pos_;
        if (peek() == '.') {
            ++pos_;
            while (digit(peek())) ++pos_;
        }
        if (peek() == 'e' || peek() == 'E') {
            ++pos_;
            if (peek() == '+' || peek() == '-') ++pos_;
            const std::size_t exponent = pos_;
            while (digit(peek())) ++pos_;
            if (pos_ == exponent) fail("Expected digits after the exponent.");
        }
        double x = 0;
        const char* first = input_.data() + begin;
        const char* last = input_.data() + pos_;
        const auto result = std::from_chars(first, last, x);
        if (result.ec == std::errc::result_out_of_range) fail("Number is outside the supported range.");
        if (result.ec != std::errc{} || result.ptr != last) fail("Invalid number.");
        return x;
    }

    double atom()
    {
        skip();
        if (take('(')) {
            const double x = sum();
            if (!take(')')) fail("Expected a closing parenthesis.");
            return x;
        }
        if (digit(peek()) || peek() == '.') return number();
        if (letter(peek())) {
            const std::size_t begin = pos_;
            while (letter(peek()) || digit(peek())) ++pos_;
            const auto name = input_.substr(begin, pos_ - begin);
            if (name == "pi") return pi;
            if (name == "e") return e;
            if (!take('(')) fail("Expected an opening parenthesis after the function.");
            const double x = sum();
            if (!take(')')) fail("Expected a closing parenthesis.");
            return function(name, x);
        }
        fail("Expected a number, constant, or opening parenthesis.");
    }

    double function(std::string_view name, double x) const
    {
        const double radians = units_ == Angle::degrees ? x * (pi / 180) : x;
        if (name == "sin") return std::sin(radians);
        if (name == "cos") return std::cos(radians);
        if (name == "tan") {
            if (std::abs(std::cos(radians)) < 1e-14) fail("Tangent is undefined at this angle.");
            return std::tan(radians);
        }
        if (name == "sqrt") {
            if (x < 0) fail("Square root requires a nonnegative input.");
            return std::sqrt(x);
        }
        if (name == "ln" || name == "log10") {
            if (x <= 0) fail("Logarithm requires a positive input.");
            return name == "ln" ? std::log(x) : std::log10(x);
        }
        if (name == "abs") return std::abs(x);
        if (name == "exp") return checked(std::exp(x));
        fail("Unknown function.");
    }
};
}

Result evaluate(std::string_view input, Angle units)
{
    if (input.size() > 512) return {0, "Expression is too long."};
    try {
        return {Parser(input, units).run(), {}};
    } catch (const std::runtime_error& ex) {
        return {0, ex.what()};
    }
}
}
