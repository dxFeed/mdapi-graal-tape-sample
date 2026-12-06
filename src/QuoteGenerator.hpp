// Copyright (c) 2026 Devexperts LLC.
// SPDX-License-Identifier: MPL-2.0

#pragma once

#include <cstdint>
#include <cstdio>
#include <string>

namespace sample {

// The values of a generated Quote record. Prices are whole cents and sizes whole shares, so that the reader compares
// them exactly.
struct Quote {
    std::int64_t timeMillis;
    std::int32_t timeSeconds;
    char bidExchange;
    std::int64_t bidCents;
    std::int64_t bidSize;
    char askExchange;
    std::int64_t askCents;
    std::int64_t askSize;
};

// The symbol of a symbol index: SYM0000, SYM0001 and on.
inline std::string symbolName(std::int32_t index) {
    char name[16];

    std::snprintf(name, sizeof(name), "SYM%04d", static_cast<int>(index));

    return name;
}

// The records of a tape go to the symbols in turn: the symbol of the record i of the tape.
inline std::int32_t symbolOfRecord(std::int64_t record, std::int32_t symbols) {
    return static_cast<std::int32_t>(record % symbols);
}

// The number of the records of a symbol in a tape of the given records.
inline std::int64_t recordsOfSymbol(std::int64_t records, std::int32_t symbols, std::int32_t symbol) {
    return records / symbols + (symbol < records % symbols ? 1 : 0);
}

// The deterministic quotes of one symbol. The records of a tape go to the symbols in turn (symbolOfRecord), so the n-th
// quote of a symbol is the record n * symbols + symbol of the tape, one millisecond apart from
// the previous record. The writer and the reader run the same generators: the reader regenerates each quote of a symbol
// as its event arrives, since the feed keeps the order of the records of a symbol.
class QuoteGenerator {
    public:
    // The time of the first record: 2026-01-05 14:30:00 UTC.
    static constexpr std::int64_t START_MILLIS = 1'767'623'400'000;

    QuoteGenerator(std::uint64_t seed, std::int32_t symbol, std::int32_t symbols)
        : state_(seed * 0x9E3779B97F4A7C15ULL + static_cast<std::uint64_t>(symbol) + 1), symbol_(symbol),
          symbols_(symbols), midCents_(10'000 + 125 * static_cast<std::int64_t>(symbol)) {
    }

    Quote next() {
        static constexpr char EXCHANGES[] = {'Q', 'N', 'P', 'K', 'Z', 'X'};

        const std::int64_t record = count_++ * symbols_ + symbol_;
        const std::int64_t timeMillis = START_MILLIS + record;

        // A random walk of the mid price, at least $1.00, and a spread of 1 to 5 cents.
        midCents_ += static_cast<std::int64_t>(random() % 7) - 3;
        midCents_ = midCents_ < 100 ? 100 : midCents_;

        const auto spread = static_cast<std::int64_t>(random() % 5) + 1;
        Quote quote{};

        quote.timeMillis = timeMillis;
        quote.timeSeconds = static_cast<std::int32_t>(timeMillis / 1000);
        quote.bidExchange = EXCHANGES[random() % sizeof(EXCHANGES)];
        quote.bidCents = midCents_;
        quote.bidSize = static_cast<std::int64_t>(random() % 50 + 1) * 100;
        quote.askExchange = EXCHANGES[random() % sizeof(EXCHANGES)];
        quote.askCents = midCents_ + spread;
        quote.askSize = static_cast<std::int64_t>(random() % 50 + 1) * 100;

        return quote;
    }

    private:
    // SplitMix64.
    std::uint64_t random() {
        std::uint64_t z = (state_ += 0x9E3779B97F4A7C15ULL);

        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;

        return z ^ (z >> 31);
    }

    std::uint64_t state_;
    std::int32_t symbol_;
    std::int32_t symbols_;
    std::int64_t midCents_;
    std::int64_t count_ = 0;
};

} // namespace sample
