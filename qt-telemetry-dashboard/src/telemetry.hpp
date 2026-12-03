#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace telemetry {
struct Sample {
    std::uint32_t sequence;
    int temperatureCentiC;
    int signalMv;
};

// V1 line: sequence,temperature-in-centi-C,signal-in-mV followed by LF.
class FrameDecoder {
public:
    static constexpr std::size_t kMaxLineBytes = 80;
    std::vector<Sample> feed(std::string_view bytes);
    std::size_t rejected() const { return rejected_; }

private:
    std::string partial_;
    std::size_t rejected_ = 0;
    bool discard_ = false;
};

Sample simulatedSample(std::uint32_t sequence);
std::string encode(Sample sample);
}
