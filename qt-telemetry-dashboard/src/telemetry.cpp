#include "telemetry.hpp"

#include <charconv>
#include <optional>

namespace telemetry {
namespace {
template <typename T>
bool parseInteger(std::string_view text, T& result) {
    if (text.empty()) return false;
    const auto parsed = std::from_chars(text.data(), text.data() + text.size(), result);
    return parsed.ec == std::errc{} && parsed.ptr == text.data() + text.size();
}

std::optional<Sample> parseLine(std::string_view line) {
    if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
    const auto first = line.find(',');
    if (first == std::string_view::npos) return std::nullopt;
    const auto second = line.find(',', first + 1);
    if (second == std::string_view::npos) return std::nullopt;

    Sample sample{};
    if (!parseInteger(line.substr(0, first), sample.sequence) ||
        !parseInteger(line.substr(first + 1, second - first - 1), sample.temperatureCentiC) ||
        !parseInteger(line.substr(second + 1), sample.signalMv) ||
        sample.temperatureCentiC < -4000 || sample.temperatureCentiC > 12500 ||
        sample.signalMv < 0 || sample.signalMv > 5000) return std::nullopt;
    return sample;
}
}

std::vector<Sample> FrameDecoder::feed(std::string_view bytes) {
    std::vector<Sample> samples;
    for (char value : bytes) {
        if (value == '\n') {
            if (discard_) {
                discard_ = false;
            } else if (const auto sample = parseLine(partial_)) {
                samples.push_back(*sample);
            } else {
                ++rejected_;
            }
            partial_.clear();
        } else if (!discard_) {
            if (partial_.size() == kMaxLineBytes) {
                ++rejected_;
                partial_.clear();
                discard_ = true;
            } else {
                partial_ += value;
            }
        }
    }
    return samples;
}

Sample simulatedSample(std::uint32_t sequence) {
    const auto phase = static_cast<int>(sequence % 80);
    const auto wave = phase < 40 ? phase : 80 - phase;
    const auto ripple = static_cast<int>(sequence % 5) - 2;
    return {sequence, 2200 + wave * 12 + ripple * 8, 2050 + wave * 27 + ripple * 21};
}

std::string encode(Sample sample) {
    return std::to_string(sample.sequence) + ',' + std::to_string(sample.temperatureCentiC) +
           ',' + std::to_string(sample.signalMv) + '\n';
}
}
