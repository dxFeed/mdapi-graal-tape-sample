// Copyright (c) 2026 Devexperts LLC.
// SPDX-License-Identifier: MPL-2.0

#include "Options.hpp"

#include <charconv>
#include <string_view>
#include <system_error>

namespace sample {

namespace {

template <typename T> bool parseNumber(std::string_view text, T minimum, T &value) {
    T parsed{};
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), parsed);

    if (error != std::errc{} || end != text.data() + text.size() || parsed < minimum) {
        return false;
    }

    value = parsed;

    return true;
}

} // namespace

const char *usage() {
    return "Usage: TapeSample [options] [file]\n"
           "\n"
           "Generates Quote records and writes them to a QD tape with the tape writer of the dxFeed Graal Native SDK.\n"
           "\n"
           "  file               the tape to write (default: quotes.qds)\n"
           "  --format <format>  binary (default) or text\n"
           "  --records <n>      the number of records (default: 1000000)\n"
           "  --symbols <n>      the number of symbols, SYM0000 and on (default: 100)\n"
           "  --batch <n>        the records of a batch (default: 100)\n"
           "  --seed <n>         the seed of the generated values (default: 1)\n"
           "  --verify           read the tape back through the feed of the SDK and compare the records\n"
           "  --fields           print the fields of the Quote record and exit\n"
           "  --help             print this text and exit\n";
}

bool parseOptions(int argc, char *argv[], Options &options, std::string &error) {
    bool fileSet = false;

    for (int i = 1; i < argc; ++i) {
        const std::string_view argument = argv[i];
        // The value of an option that takes one.
        const auto value = [&](std::string_view &text) {
            if (i + 1 >= argc) {
                error = "the option " + std::string(argument) + " needs a value";

                return false;
            }

            text = argv[++i];

            return true;
        };
        std::string_view text;

        if (argument == "--help" || argument == "-h") {
            options.help = true;
        } else if (argument == "--verify") {
            options.verify = true;
        } else if (argument == "--fields") {
            options.fields = true;
        } else if (argument == "--format") {
            if (!value(text)) {
                return false;
            }

            if (text != "binary" && text != "text") {
                error = "the format is binary or text, not '" + std::string(text) + "'";

                return false;
            }

            options.format = text;
        } else if (argument == "--records") {
            if (!value(text) || !parseNumber<std::int64_t>(text, 0, options.records)) {
                error = error.empty() ? "the number of records is 0 or more, not '" + std::string(text) + "'" : error;

                return false;
            }
        } else if (argument == "--symbols") {
            if (!value(text) || !parseNumber<std::int32_t>(text, 1, options.symbols) || options.symbols > 10000) {
                error = error.empty() ? "the number of symbols is from 1 to 10000, not '" + std::string(text) + "'"
                                      : error;

                return false;
            }
        } else if (argument == "--batch") {
            if (!value(text) || !parseNumber<std::int32_t>(text, 1, options.batch)) {
                error = error.empty() ? "the batch is 1 or more records, not '" + std::string(text) + "'" : error;

                return false;
            }
        } else if (argument == "--seed") {
            if (!value(text) || !parseNumber<std::uint64_t>(text, 0, options.seed)) {
                error = error.empty() ? "the seed is a number from 0, not '" + std::string(text) + "'" : error;

                return false;
            }
        } else if (!argument.empty() && argument[0] == '-') {
            error = "unknown option " + std::string(argument);

            return false;
        } else if (fileSet) {
            error = "one file only, not also '" + std::string(argument) + "'";

            return false;
        } else {
            options.file = argument;
            fileSet = true;
        }
    }

    return true;
}

} // namespace sample
