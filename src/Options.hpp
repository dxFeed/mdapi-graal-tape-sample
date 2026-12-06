// Copyright (c) 2026 Devexperts LLC.
// SPDX-License-Identifier: MPL-2.0

#pragma once

#include <cstdint>
#include <string>

namespace sample {

// The command line of the sample.
struct Options {
    // The file of the tape.
    std::string file = "quotes.qds";
    // binary or text.
    std::string format = "binary";
    std::int64_t records = 1'000'000;
    std::int32_t symbols = 100;
    // The records of a batch: dxfg_v4_tape_writer_end_batch() after each of them.
    std::int32_t batch = 100;
    std::uint64_t seed = 1;
    // Read the tape back through the feed of the SDK and compare each record with the generated one.
    bool verify = false;
    // Print the fields of the Quote record and exit.
    bool fields = false;
    bool help = false;

    // The address of the tape for dxfg_v4_tape_writer_open(): the file and its options.
    std::string address() const {
        return "tape:" + file + "[format=" + format + "]";
    }
};

// Parses the arguments; returns false and fills the error on a wrong one.
bool parseOptions(int argc, char *argv[], Options &options, std::string &error);

// The text of --help.
const char *usage();

} // namespace sample
