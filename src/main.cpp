// Copyright (c) 2026 Devexperts LLC.
// SPDX-License-Identifier: MPL-2.0

// TapeSample: generates Quote records and writes them to a QD tape with the tape writer of the dxFeed Graal Native SDK
// (the dxfg_v4_tape_ functions of dxfg_v4_tape.h), then optionally reads the tape back through the feed of the SDK.

#include "Options.hpp"
#include "QuoteGenerator.hpp"
#include "TapeWriter.hpp"
#include "Verify.hpp"

#include <dxfg_api.h>

#include <chrono>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <iostream>
#include <string>
#include <system_error>
#include <vector>

namespace {

using namespace sample;

// Prints the fields of the Quote record of the scheme: their numbers, names and QD serial types. The scheme functions
// need no writer and no isolate.
void printQuoteFields() {
    const char *version = nullptr;
    const std::int32_t record = findRecord("Quote");
    std::int32_t count = 0;

    dxfg_v4_tape_get_qd_version(&version);
    dxfg_v4_tape_get_field_count(record, &count);
    std::cout << "The fields of the Quote record of the dxFeed scheme of " << (version != nullptr ? version : "QD")
              << " (number, name, QD serial type id):\n";

    for (std::int32_t field = 0; field < count; ++field) {
        const char *name = nullptr;
        std::int32_t serialType = 0;

        dxfg_v4_tape_get_field_name(record, field, &name);
        dxfg_v4_tape_get_field_serial_type(record, field, &serialType);
        std::cout << "  " << field << ' ' << name << ' ' << serialType << '\n';
    }
}

// The fields that the sample sets, in the order of the names below.
enum QuoteField { BID_TIME, BID_EXCHANGE, BID_PRICE, BID_SIZE, ASK_TIME, ASK_EXCHANGE, ASK_PRICE, ASK_SIZE };

const std::vector<const char *> QUOTE_FIELD_NAMES = {"BidTime", "BidExchangeCode", "BidPrice", "BidSize",
                                                     "AskTime", "AskExchangeCode", "AskPrice", "AskSize"};

// Writes the records of the options to the tape; returns the time it took in seconds.
double writeTape(const Options &options) {
    // The record is found once; its fields are found once per writer.
    const std::int32_t quote = findRecord("Quote");
    TapeWriter writer(options.address());
    const std::vector<std::int32_t> field = writer.findFields(quote, QUOTE_FIELD_NAMES);

    std::vector<std::string> symbols;
    std::vector<QuoteGenerator> generators;

    for (std::int32_t symbol = 0; symbol < options.symbols; ++symbol) {
        symbols.push_back(symbolName(symbol));
        generators.emplace_back(options.seed, symbol, options.symbols);
    }

    const auto start = std::chrono::steady_clock::now();
    std::int32_t inBatch = 0;

    for (std::int64_t i = 0; i < options.records; ++i) {
        const auto symbol = static_cast<std::size_t>(symbolOfRecord(i, options.symbols));
        const Quote q = generators[symbol].next();

        // A record: begin, set the fields (a field that is not set is 0), end.
        writer.beginRecord(quote, symbols[symbol], q.timeMillis);
        writer.setInt(field[BID_TIME], q.timeSeconds);
        writer.setInt(field[BID_EXCHANGE], q.bidExchange);
        writer.setDouble(field[BID_PRICE], static_cast<double>(q.bidCents) / 100.0);
        writer.setDouble(field[BID_SIZE], static_cast<double>(q.bidSize));
        writer.setInt(field[ASK_TIME], q.timeSeconds);
        writer.setInt(field[ASK_EXCHANGE], q.askExchange);
        writer.setDouble(field[ASK_PRICE], static_cast<double>(q.askCents) / 100.0);
        writer.setDouble(field[ASK_SIZE], static_cast<double>(q.askSize));
        writer.endRecord();

        // A batch: the records that QD would get in one piece of data, e.g. one message of a feed.
        if (++inBatch == options.batch) {
            writer.endBatch();
            inBatch = 0;
        }
    }

    // The close ends the last batch and reports an error of the file, if any.
    writer.close();

    return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
}

} // namespace

int main(int argc, char *argv[]) {
    Options options;
    std::string error;

    if (!parseOptions(argc, argv, options, error)) {
        std::cerr << "TapeSample: " << error << "\n\n" << usage();

        return 2;
    }

    if (options.help) {
        std::cout << usage();

        return 0;
    }

    // The writer is in the SDK 3.20.0 and later, not in its iOS builds.
    std::int32_t available = 0;

    if (dxfg_v4_tape_is_available(&available) != DXFG_EXECUTE_SUCCESSFULLY || available != 1) {
        std::cerr << "TapeSample: this build of the dxFeed Graal Native SDK has no tape writer\n";

        return 1;
    }

    try {
        if (options.fields) {
            printQuoteFields();

            return 0;
        }

        const double seconds = writeTape(options);
        std::error_code sizeError;
        const auto bytes = std::filesystem::file_size(options.file, sizeError);

        std::cout << "Wrote " << options.records << " Quote records of " << options.symbols << " symbols to "
                  << options.file << " (" << options.format << ", " << (sizeError ? 0 : bytes) << " bytes) in "
                  << seconds << " s";

        if (seconds > 0) {
            std::cout << ", " << static_cast<std::int64_t>(static_cast<double>(options.records) / seconds)
                      << " records/s";
        }

        std::cout << std::endl;

        if (options.verify) {
            return verifyTape(options) ? 0 : 1;
        }
    } catch (const std::exception &e) {
        std::cerr << "TapeSample: " << e.what() << '\n';

        return 1;
    }

    return 0;
}
