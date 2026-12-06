// Copyright (c) 2026 Devexperts LLC.
// SPDX-License-Identifier: MPL-2.0

#pragma once

#include "Options.hpp"

namespace sample {

// Reads the tape of the options back through the feed of the SDK (an isolate, a STREAM_FEED endpoint connected to the
// file) and compares each Quote event with the record that the generators made. Prints the result; returns true when
// the tape has exactly the generated records.
bool verifyTape(const Options &options);

} // namespace sample
