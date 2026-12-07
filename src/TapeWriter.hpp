// Copyright (c) 2026 Devexperts LLC.
// SPDX-License-Identifier: MPL-2.0

#pragma once

#include <dxfg_api.h>

#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace sample {

// An error of the tape writer, with the message that the writer keeps.
class TapeError : public std::runtime_error {
    public:
    using std::runtime_error::runtime_error;
};

// The number of a record of the default dxFeed scheme, e.g. "Quote". It does not depend on a writer, so it is found
// once.
inline std::int32_t findRecord(const char *name) {
    std::int32_t record = -1;

    if (dxfg_v4_tape_find_record(name, &record) != DXFG_EXECUTE_SUCCESSFULLY) {
        throw TapeError(std::string("the tape writer has no record ") + name);
    }

    return record;
}

// A thin owner of a dxfg_v4_tape_writer_t: it opens the writer, turns a failed call into a TapeError with the message
// of the writer, and releases the writer. The calls are inline: a call of the writer costs a few nanoseconds.
//
// One thread at a time uses a writer.
class TapeWriter {
    public:
    // Opens the tape: creates or truncates its file. The address is the file with its options, e.g.
    // "tape:quotes.qds[format=text]".
    explicit TapeWriter(const std::string &address) {
        char error[512] = {};

        if (dxfg_v4_tape_writer_open(address.c_str(), error, static_cast<std::int32_t>(sizeof(error)), &writer_) !=
            DXFG_EXECUTE_SUCCESSFULLY) {
            throw TapeError("cannot open the tape '" + address + "': " + error);
        }
    }

    // Releases the writer, closing it first when close() was not called; the error of that close is lost, so call
    // close() to know that the tape is complete.
    ~TapeWriter() {
        dxfg_v4_tape_writer_release(writer_);
    }

    TapeWriter(const TapeWriter &) = delete;
    TapeWriter &operator=(const TapeWriter &) = delete;

    // The numbers of fields of a record for this writer, in the order of the names. They depend on the options of the
    // writer (with time=field, EventTime and EventSequence come first), so they are found after it is opened.
    std::vector<std::int32_t> findFields(std::int32_t record, const std::vector<const char *> &names) {
        std::vector<std::int32_t> fields(names.size(), -1);

        check(dxfg_v4_tape_writer_find_fields(writer_, record, names.data(), static_cast<std::int32_t>(names.size()),
                                              fields.data()),
              "cannot find the fields");

        return fields;
    }

    // Opens a record with its symbol and the time of its event. A failed begin opens no record when the writer cannot
    // write (closed, or an error of its file), so it is checked.
    void beginRecord(std::int32_t record, std::string_view symbol, std::int64_t timeMillis) {
        check(dxfg_v4_tape_writer_begin_record(writer_, record, symbol.data(), static_cast<std::int32_t>(symbol.size()),
                                               0, timeMillis),
              "cannot begin a record");
    }

    // The setters need no check of their own: a failed setter makes the record fail, and endRecord() reports the
    // first error of the record.
    void setInt(std::int32_t field, std::int32_t value) {
        dxfg_v4_tape_writer_set_int(writer_, field, value);
    }

    // A decimal field (e.g. BidPrice) from a double, rounded as QD rounds it.
    void setDouble(std::int32_t field, double value) {
        dxfg_v4_tape_writer_set_double(writer_, field, value);
    }

    // Writes the record, or reports the first error of a call inside it (the record is then not written).
    void endRecord() {
        check(dxfg_v4_tape_writer_end_record(writer_), "cannot write a record");
    }

    // Ends a batch of records, as one batch of data of QD.
    void endBatch() {
        check(dxfg_v4_tape_writer_end_batch(writer_), "cannot end a batch");
    }

    // Writes the rest and the end of the tape and closes the file. An error of the file can come only here.
    void close() {
        const std::int32_t result = dxfg_v4_tape_writer_close(writer_);

        if (result == DXFG_V4_TAPE_RECORD_DISCARDED) {
            throw TapeError("the tape is closed with a record open: that record is not written");
        }

        check(result, "cannot close the tape");
    }

    private:
    void check(std::int32_t result, const char *what) {
        if (result != DXFG_EXECUTE_SUCCESSFULLY) {
            throw TapeError(std::string(what) + ": " + lastError());
        }
    }

    std::string lastError() {
        char message[512] = {};
        std::int32_t code = DXFG_V4_TAPE_ERROR_NONE;

        if (dxfg_v4_tape_writer_get_error(writer_, message, static_cast<std::int32_t>(sizeof(message)), &code) !=
            DXFG_EXECUTE_SUCCESSFULLY) {
            return "no error message";
        }

        return std::string(message) + " (code " + std::to_string(code) + ")";
    }

    dxfg_v4_tape_writer_t *writer_ = nullptr;
};

} // namespace sample
