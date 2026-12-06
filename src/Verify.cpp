// Copyright (c) 2026 Devexperts LLC.
// SPDX-License-Identifier: MPL-2.0

#include "Verify.hpp"

#include "QuoteGenerator.hpp"

#include <dxfg_api.h>

#include <chrono>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

namespace sample {

namespace {

// The events that one poll returns at most, the longest wait of a poll, and how long the reader waits for data while
// the endpoint is still connected.
constexpr std::int32_t POLL_LIMIT = 4096;
constexpr std::int64_t POLL_TIMEOUT_MILLIS = 100;
constexpr auto IDLE_LIMIT = std::chrono::seconds(30);
// The mismatches that are printed in full.
constexpr std::int64_t PRINTED_MISMATCHES = 5;

// The text of the pending Java exception of the thread, which a failed call of the SDK leaves.
std::string takeException(graal_isolatethread_t *thread) {
    dxfg_v4_exception_t *exception = nullptr;

    if (dxfg_v4_get_and_clear_thread_exception(thread, &exception) != DXFG_EXECUTE_SUCCESSFULLY ||
        exception == nullptr) {
        return "no exception";
    }

    std::string text = exception->class_name != nullptr ? exception->class_name : "exception";

    if (exception->message != nullptr) {
        text += ": ";
        text += exception->message;
    }

    dxfg_v4_Exception_release(thread, exception);

    return text;
}

// The isolate and the objects of the feed, released in the reverse order.
struct Feed {
    graal_isolate_t *isolate = nullptr;
    graal_isolatethread_t *thread = nullptr;
    dxfg_v4_endpoint_t *endpoint = nullptr;
    dxfg_v4_feed_t *feed = nullptr;
    dxfg_v4_subscription_t *subscription = nullptr;
    dxfg_v4_event_queue_t *queue = nullptr;

    Feed() = default;
    Feed(const Feed &) = delete;
    Feed &operator=(const Feed &) = delete;

    ~Feed() {
        if (thread == nullptr) {
            return;
        }

        if (queue != nullptr) {
            dxfg_v4_JavaObjectHandler_release(thread, &queue->handler);
        }

        if (subscription != nullptr) {
            dxfg_v4_DXFeedSubscription_close(thread, subscription);
            dxfg_v4_JavaObjectHandler_release(thread, &subscription->handler);
        }

        if (feed != nullptr) {
            dxfg_v4_JavaObjectHandler_release(thread, &feed->handler);
        }

        if (endpoint != nullptr) {
            dxfg_v4_DXEndpoint_closeAndAwaitTermination(thread, endpoint);
            dxfg_v4_JavaObjectHandler_release(thread, &endpoint->handler);
        }

        // The threads of an open endpoint would keep the isolate from tearing down.
        dxfg_v4_system_close_all_and_await_termination(thread);
        graal_tear_down_isolate(thread);
    }

    // Creates the isolate and a STREAM_FEED endpoint (it delivers every record, nothing is conflated) with a queue of
    // Quote events for all the symbols; returns false and fills the error on a failure.
    bool open(std::string &error) {
        if (graal_create_isolate(nullptr, &isolate, &thread) != 0) {
            thread = nullptr;
            error = "cannot create the isolate of the SDK";

            return false;
        }

        dxfg_v4_endpoint_builder_t *builder = nullptr;

        if (dxfg_v4_DXEndpoint_newBuilder(thread, &builder) != DXFG_EXECUTE_SUCCESSFULLY) {
            error = "cannot create an endpoint builder: " + takeException(thread);

            return false;
        }

        const bool built =
            dxfg_v4_DXEndpoint_Builder_withRole(thread, builder, DXFG_ENDPOINT_ROLE_STREAM_FEED) ==
                DXFG_EXECUTE_SUCCESSFULLY &&
            // The wildcard symbol subscribes to every symbol of the tape, so that an unexpected one is seen too.
            dxfg_v4_DXEndpoint_Builder_withProperty(thread, builder, "dxfeed.wildcard.enable", "true") ==
                DXFG_EXECUTE_SUCCESSFULLY &&
            dxfg_v4_DXEndpoint_Builder_build(thread, builder, &endpoint) == DXFG_EXECUTE_SUCCESSFULLY;

        if (!built) {
            endpoint = nullptr;
            error = "cannot create the endpoint: " + takeException(thread);
        }

        dxfg_v4_JavaObjectHandler_release(thread, &builder->handler);

        if (!built) {
            return false;
        }

        dxfg_wildcard_symbol_t wildcard{{WILDCARD}};

        // The queue is created before the symbols are added.
        if (dxfg_v4_DXEndpoint_getFeed(thread, endpoint, &feed) != DXFG_EXECUTE_SUCCESSFULLY ||
            dxfg_v4_DXFeed_createSubscription(thread, feed, DXFG_EVENT_QUOTE, &subscription) !=
                DXFG_EXECUTE_SUCCESSFULLY ||
            dxfg_v4_EventQueue_new(thread, subscription, &queue) != DXFG_EXECUTE_SUCCESSFULLY ||
            dxfg_v4_DXFeedSubscription_addSymbol(thread, subscription, &wildcard.supper) != DXFG_EXECUTE_SUCCESSFULLY) {
            error = "cannot subscribe to the Quote events: " + takeException(thread);

            return false;
        }

        return true;
    }
};

// The expected records of a symbol: its generator and the number of its records in the tape.
struct SymbolState {
    QuoteGenerator generator;
    std::int64_t expected;
    std::int64_t received = 0;
};

class Checker {
    public:
    explicit Checker(const Options &options) {
        for (std::int32_t symbol = 0; symbol < options.symbols; ++symbol) {
            const std::int64_t expected = recordsOfSymbol(options.records, options.symbols, symbol);

            symbols_.push_back(SymbolState{QuoteGenerator(options.seed, symbol, options.symbols), expected});
            index_.emplace(symbolName(symbol), symbol);
        }

        expected_ = options.records;
    }

    void check(const dxfg_event_type_t *event) {
        ++received_;

        if (event == nullptr || event->clazz != DXFG_EVENT_QUOTE) {
            mismatch("an event that is not a Quote");

            return;
        }

        const auto *quote = reinterpret_cast<const dxfg_quote_t *>(event);
        const char *symbol = quote->market_event.event_symbol;
        const auto found = symbol != nullptr ? index_.find(symbol) : index_.end();

        if (found == index_.end()) {
            mismatch(std::string("a Quote of an unexpected symbol ") + (symbol != nullptr ? symbol : "(null)"));

            return;
        }

        SymbolState &state = symbols_[static_cast<std::size_t>(found->second)];

        if (state.received++ >= state.expected) {
            mismatch(std::string("an extra Quote of ") + symbol);

            return;
        }

        const Quote q = state.generator.next();
        const bool same = quote->bid_time == q.timeSeconds * 1000LL && quote->bid_exchange_code == q.bidExchange &&
                          cents(quote->bid_price) == q.bidCents && whole(quote->bid_size) == q.bidSize &&
                          quote->ask_time == q.timeSeconds * 1000LL && quote->ask_exchange_code == q.askExchange &&
                          cents(quote->ask_price) == q.askCents && whole(quote->ask_size) == q.askSize;

        if (!same) {
            mismatch(std::string("Quote ") + symbol + " #" + std::to_string(state.received) + ": read bid " +
                     std::to_string(quote->bid_price) + " x " + std::to_string(quote->bid_size) + ", ask " +
                     std::to_string(quote->ask_price) + " x " + std::to_string(quote->ask_size) + "; written bid " +
                     std::to_string(q.bidCents / 100.0) + " x " + std::to_string(q.bidSize) + ", ask " +
                     std::to_string(q.askCents / 100.0) + " x " + std::to_string(q.askSize));
        }
    }

    // Prints the result; true when every generated record came back, unchanged, and nothing else.
    bool report() const {
        std::int64_t missing = 0;

        for (const auto &state : symbols_) {
            missing += state.received < state.expected ? state.expected - state.received : 0;
        }

        if (mismatches_ == 0 && missing == 0 && received_ == expected_) {
            std::cout << "Read back " << received_ << " Quote events through the feed of the SDK: all " << expected_
                      << " records match" << std::endl;

            return true;
        }

        std::cout << "Read back " << received_ << " Quote events of " << expected_ << " records: " << mismatches_
                  << " mismatched or unexpected, " << missing << " missing" << std::endl;

        return false;
    }

    private:
    static std::int64_t cents(double price) {
        return std::isfinite(price) ? std::llround(price * 100.0) : -1;
    }

    static std::int64_t whole(double size) {
        return std::isfinite(size) ? std::llround(size) : -1;
    }

    void mismatch(const std::string &text) {
        if (mismatches_++ < PRINTED_MISMATCHES) {
            std::cout << "Mismatch: " << text << '\n';
        }
    }

    std::vector<SymbolState> symbols_{};
    std::unordered_map<std::string, std::int32_t> index_{};
    std::int64_t expected_ = 0;
    std::int64_t received_ = 0;
    std::int64_t mismatches_ = 0;
};

// The address of the file connector of QD, at the full speed, with the slashes that QD takes on every platform.
std::string fileAddress(const std::string &file) {
    return "file:" + std::filesystem::path(file).generic_string() + "[speed=max]";
}

} // namespace

bool verifyTape(const Options &options) {
    Feed feed;
    std::string error;

    if (!feed.open(error)) {
        std::cerr << "TapeSample: " << error << '\n';

        return false;
    }

    Checker checker(options);
    const std::string address = fileAddress(options.file);

    if (dxfg_v4_DXEndpoint_connect(feed.thread, feed.endpoint, address.c_str()) != DXFG_EXECUTE_SUCCESSFULLY) {
        std::cerr << "TapeSample: cannot connect to " << address << ": " << takeException(feed.thread) << '\n';

        return false;
    }

    // The file connector disconnects at the end of the file, once it has passed every record to the subscription. So
    // the events are taken until the endpoint is not connected and its last records are drained from the queue.
    auto lastData = std::chrono::steady_clock::now();
    bool draining = false;

    while (true) {
        dxfg_v4_event_type_list *events = nullptr;
        const std::int32_t result =
            dxfg_v4_EventQueue_poll(feed.thread, feed.queue, draining ? 0 : POLL_TIMEOUT_MILLIS, POLL_LIMIT, &events);

        if (result == DXFG_EXECUTE_SUCCESSFULLY) {
            for (std::int32_t i = 0; i < events->size; ++i) {
                checker.check(events->elements[i]);
            }

            dxfg_v4_event_type_list_release(feed.thread, events);
            lastData = std::chrono::steady_clock::now();

            continue;
        }

        if (result != DXFG_EVENT_QUEUE_NO_EVENTS) {
            std::cerr << "TapeSample: cannot poll the events: "
                      << (result == DXFG_EVENT_QUEUE_CLOSED ? "the queue is closed" : takeException(feed.thread))
                      << '\n';

            return false;
        }

        if (draining) {
            break;
        }

        dxfg_v4_endpoint_state_t state = DXFG_ENDPOINT_STATE_CONNECTED;

        if (dxfg_v4_DXEndpoint_getState(feed.thread, feed.endpoint, &state) != DXFG_EXECUTE_SUCCESSFULLY) {
            std::cerr << "TapeSample: cannot get the state of the endpoint: " << takeException(feed.thread) << '\n';

            return false;
        }

        if (state == DXFG_ENDPOINT_STATE_NOT_CONNECTED) {
            // Waits until the endpoint has processed what it received, then drains the queue.
            dxfg_v4_DXEndpoint_awaitProcessed(feed.thread, feed.endpoint);
            draining = true;
        } else if (std::chrono::steady_clock::now() - lastData > IDLE_LIMIT) {
            std::cerr << "TapeSample: no data from " << address << " for "
                      << std::chrono::duration_cast<std::chrono::seconds>(IDLE_LIMIT).count() << " s\n";

            return false;
        }
    }

    return checker.report();
}

} // namespace sample
