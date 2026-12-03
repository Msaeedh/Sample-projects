#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <string_view>

#ifndef LOG_TALLY_VERSION
#define LOG_TALLY_VERSION "development"
#endif

namespace {
constexpr std::array<std::string_view, 4> names{"INFO", "WARN", "ERROR", "DEBUG"};

void usage(std::ostream& out) {
    out << "Usage: log-tally [FILE|-]\n"
           "Count INFO, WARN, ERROR, and DEBUG records. Defaults to stdin.\n"
           "Each record starts with an uppercase level followed by whitespace or end of line.\n";
}

int summarize(std::istream& input, std::ostream& output) {
    std::array<std::uint64_t, names.size()> counts{};
    std::uint64_t other = 0;
    std::uint64_t total = 0;

    for (std::string line; std::getline(input, line);) {
        const auto start = line.find_first_not_of(" \t\r");
        if (start == std::string::npos) {
            continue;
        }

        ++total;
        std::string_view token(line);
        token.remove_prefix(start);
        token = token.substr(0, token.find_first_of(" \t\r"));

        bool matched = false;
        for (std::size_t i = 0; i < names.size(); ++i) {
            if (token == names[i]) {
                ++counts[i];
                matched = true;
                break;
            }
        }
        if (!matched) {
            ++other;
        }
    }

    if (!input.eof() || input.bad()) {
        std::cerr << "log-tally: failed to read input\n";
        return 1;
    }

    output << "{";
    for (std::size_t i = 0; i < names.size(); ++i) {
        output << "\"" << names[i] << "\":" << counts[i] << ",";
    }
    output << "\"OTHER\":" << other << ",\"total\":" << total << "}\n";
    return output ? 0 : 1;
}
}  // namespace

int main(int argc, char** argv) {
    if (argc > 2) {
        usage(std::cerr);
        return 2;
    }
    if (argc == 1 || std::string_view(argv[1]) == "-") {
        return summarize(std::cin, std::cout);
    }

    const std::string_view arg(argv[1]);
    if (arg == "--help" || arg == "-h") {
        usage(std::cout);
        return 0;
    }
    if (arg == "--version") {
        std::cout << "log-tally " << LOG_TALLY_VERSION << '\n';
        return 0;
    }
    if (!arg.empty() && arg.front() == '-') {
        std::cerr << "log-tally: unknown option '" << arg << "'\n";
        return 2;
    }

    std::ifstream input(argv[1]);
    if (!input) {
        std::cerr << "log-tally: cannot open '" << arg << "'\n";
        return 1;
    }
    return summarize(input, std::cout);
}
