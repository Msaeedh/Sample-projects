#pragma once
#include <string>
#include <string_view>

namespace calc {
enum class Angle { degrees, radians };

struct Result {
    double value = 0;
    std::string error;
    explicit operator bool() const noexcept { return error.empty(); }
};

Result evaluate(std::string_view input, Angle units = Angle::degrees);
}
