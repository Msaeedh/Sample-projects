#include "telemetry.hpp"

#include <cstdlib>
#include <iostream>

namespace {
void require(bool condition, const char* error) {
    if (condition) return;
    std::cerr << error << '\n';
    std::exit(EXIT_FAILURE);
}
}

int main() {
    telemetry::FrameDecoder decoder;
    require(decoder.feed("42,23").empty(), "partial frame was emitted");
    const auto first = decoder.feed("21,2300\r\n43,-4000,0\n");
    require(first.size() == 2, "fragmented or batched frame lost");
    require(first[0].sequence == 42 && first[0].temperatureCentiC == 2321 &&
            first[0].signalMv == 2300, "positive frame was decoded incorrectly");
    require(first[1].temperatureCentiC == -4000 && first[1].signalMv == 0,
            "lower-bound frame was decoded incorrectly");

    require(decoder.feed("1,12501,100\n1,2000,5001\n-1,2000,100\n")
                .empty(), "an out-of-range frame was accepted");
    require(decoder.feed("1,2000,8,2\n1,2000x,8\n4294967296,2000,8\n")
                .empty(), "a malformed or overflowing frame was accepted");
    require(decoder.rejected() == 6, "rejection count is wrong");

    const auto oversized = std::string(5000, 'X');
    require(decoder.feed(oversized).empty(), "oversized partial frame was emitted");
    require(decoder.feed(oversized).empty(), "discarded frame was emitted");
    const auto recovered = decoder.feed("\n9,12500,5000\n");
    require(decoder.rejected() == 7 && recovered.size() == 1 && recovered[0].sequence == 9,
            "oversized frame did not resynchronize");

    const auto generated = telemetry::simulatedSample(105);
    const auto again = telemetry::simulatedSample(105);
    require(generated.signalMv == again.signalMv && generated.temperatureCentiC == again.temperatureCentiC,
            "simulator is not deterministic");
    const auto roundTrip = decoder.feed(telemetry::encode(generated));
    require(roundTrip.size() == 1 && roundTrip[0].sequence == 105 &&
            roundTrip[0].signalMv == generated.signalMv, "simulated frame failed round trip");
    std::cout << "Telemetry checks passed\n";
}
