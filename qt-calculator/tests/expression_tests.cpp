#include "expression.hpp"
#include <cmath>
#include <iostream>
#include <string>

int main()
{
    using calc::Angle;
    int failures = 0;
    auto expect = [&](const char* input, double want, Angle units = Angle::degrees) {
        auto got = calc::evaluate(input, units);
        if (!got || std::abs(got.value - want) > 1e-11) {
            std::cerr << input << " expected " << want << ", got " << got.value << " " << got.error << '\n';
            ++failures;
        }
    };
    expect("2+3*4", 14);
    expect("(2+3)*4", 20);
    expect("2^3^2", 512);
    expect("-2^2", -4);
    expect("2^-2", .25);
    expect("-(3-.5)", -2.5);
    expect("1.e2 + 5E-1", 100.5);
    expect("sin(30)", .5);
    expect("sin(pi/2)", 1, Angle::radians);
    expect("cos(pi)", -1, Angle::radians);
    expect("sqrt(16)+ln(e)+log10(100)+abs(-4)", 11);
    for (auto bad : {"", "2/0", "0^-1", "sqrt(-1)", "ln(0)", "tan(90)", "2(3)", "5e-", "oops(1)", "(-2)^.5", "1e999", "."}) {
        if (calc::evaluate(bad)) { std::cerr << "Accepted invalid expression: " << bad << '\n'; ++failures; }
    }
    const std::string deep(100, '(');
    if (calc::evaluate(deep)) ++failures;
    if (calc::evaluate(std::string(513, '1'))) ++failures;
    return failures ? 1 : 0;
}
