# mdapi-graal-tape-sample

A small C++17 program that writes a QD tape with the tape writer of the
[dxFeed Graal Native SDK](https://github.com/dxFeed/dxfeed-graal-native-sdk): it generates Quote records and writes them
to a binary or text tape with the `dxfg_v4_tape_*` functions, then reads the tape back through the feed of the SDK and
checks that every record came back unchanged.

The tape writer is native code inside the SDK library. It needs no isolate and runs no Java code: one thread writes
millions of records per second, and the bytes of the tape are those that QD writes for the same records. Any QD or dxFeed
tool reads the tape as any other QD tape.

## Requirements

- CMake 3.21 or newer and a C++17 compiler (Visual Studio 2019 or newer, GCC 9 or newer, Clang).
- Windows x64 or Linux x64 (glibc). The CI of this repository builds and runs the sample on both. The SDK archives of
  Linux aarch64 and macOS are pinned too and are expected to work, but they are not tested here.
- The dxFeed Graal Native SDK 3.20.0 or newer (the release that has the tape writer). CMake downloads it.

## Build and run

Windows (a Developer PowerShell, or any shell where CMake finds Visual Studio):

```powershell
cmake -S . -B build
cmake --build build --config Release
.\build\Release\TapeSample.exe --verify
```

Linux:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/TapeSample --verify
```

The run writes `quotes.qds` in the current directory and reads it back:

```text
Wrote 1000000 Quote records of 100 symbols to quotes.qds (binary, 47380202 bytes) in 0.24 s, 4099042 records/s
...
Read back 1000000 Quote events through the feed of the SDK: all 1000000 records match
```

The lines between them are the log of QD in the feed that reads the tape back. Its warnings about the `TICKER_DATA` and
`HISTORY_DATA` messages are expected: the reading endpoint takes only the stream data, which is all a tape has.

`ctest` in the build directory writes binary and text tapes, including one that ends with a part of a batch and an
empty one, and reads each back (`ctest -C Release` on Windows).

### Options

```text
TapeSample [options] [file]

  file               the tape to write (default: quotes.qds)
  --format <format>  binary (default) or text
  --records <n>      the number of records (default: 1000000)
  --symbols <n>      the number of symbols, SYM0000 and on (default: 100)
  --batch <n>        the records of a batch (default: 100)
  --seed <n>         the seed of the generated values (default: 1)
  --verify           read the tape back through the feed of the SDK and compare the records
  --fields           print the fields of the Quote record and exit
  --help             print this text and exit
```

The generated values depend only on the options, so the same options write the same binary tape, byte for byte, on
every platform. A text tape has its times in the local time zone and its lines ended as on the platform, as QD writes
them.

## How the sample writes a tape

The code is in [src/main.cpp](src/main.cpp) and a thin C++ owner of the writer in [src/TapeWriter.hpp](src/TapeWriter.hpp).
The steps are those of every program that writes a tape:

1. `dxfg_v4_tape_is_available()` tells whether the SDK build has the writer (its iOS builds have none).
2. `dxfg_v4_tape_find_record("Quote", &record)` finds the record once; its number does not depend on a writer.
3. `dxfg_v4_tape_writer_open("tape:quotes.qds[format=text]", ...)` opens the tape. The address is the one of a QD tape:
   the file and its options (`format`, `time`, `opt`).
4. `dxfg_v4_tape_writer_find_fields()` finds the fields of the record for this writer, once: their numbers depend on
   the options of the writer (with `time=field` the fields `EventTime` and `EventSequence` come first).
5. For each record: `dxfg_v4_tape_writer_begin_record()` with the symbol and the time of the event, a setter per field
   (`set_int` for times and exchange codes, `set_double` for prices and sizes, rounded as QD rounds them), and
   `dxfg_v4_tape_writer_end_record()`. A field that is not set is 0.
6. `dxfg_v4_tape_writer_end_batch()` after each batch: the records that QD would get in one piece of data.
7. `dxfg_v4_tape_writer_close()` writes the rest and the end of the tape. Check its result: an error of the file may come
   only here. `dxfg_v4_tape_writer_release()` frees the writer.

Error handling: each function returns 0 on success and -1 on error, and the writer keeps the message of its last error
(`dxfg_v4_tape_writer_get_error()`), which `TapeWriter` turns into an exception. A failed setter makes its record fail:
`end_record` then returns the first error of the record and the record is not written, so the sample checks `begin_record`
and `end_record` only. An error of the file is sticky: every later call returns it.

The writer also takes a batch of records in one call (`dxfg_v4_tape_writer_write_batch()`), which suits the languages
whose calls into C are expensive. The reference of every function is in
[dxfg_v4_tape.h](https://github.com/dxFeed/dxfeed-graal-native-sdk/blob/v3.20.0/src/main/c/api/dxfg_v4_tape.h), and
[the tape page of the wrapper guide](https://github.com/dxFeed/dxfeed-graal-native-sdk/blob/v3.20.0/docs/wrapper-guide/tape.md)
says which way of writing suits which language, how the writer uses threads and what it does not support. Both files are
also in the SDK archive.

## Reading the tape back

`--verify` reads the tape through the feed of the SDK ([src/Verify.cpp](src/Verify.cpp)): it creates an isolate, an
endpoint with the role `STREAM_FEED` (it delivers every record, nothing is conflated), a subscription to the Quote
events of all symbols with an event queue, and connects the endpoint to `file:quotes.qds[speed=max]`. Each event is
compared with the record that the generator made for it.

Any QD tool reads the tape too, e.g. the `dump` tool of the QDS tools of [QD](https://github.com/devexperts/QD):

```sh
java -cp "<the QD jars>" com.devexperts.qd.tools.Tools dump "file:quotes.qds[speed=max]"
```

## Where the SDK comes from

[cmake/DxFeedGraalNativeSdk.cmake](cmake/DxFeedGraalNativeSdk.cmake) gets the SDK with `FetchContent` and defines its
imported target `DxFeedGraalNativeSdk` (the shared library and the headers). The build copies the library next to the
executable. The archive comes from the first of these:

1. `DXFEED_GRAAL_NATIVE_SDK_URL`, a CMake variable or an environment variable: the URL or the local path of any SDK
   archive. Give its SHA-256 with `DXFEED_GRAAL_NATIVE_SDK_URL_SHA256` to have it checked.

   ```sh
   cmake -S . -B build -DDXFEED_GRAAL_NATIVE_SDK_URL=/path/to/graal-native-sdk-3.20.0-amd64-linux.zip
   ```

2. `third_party/graal-native-sdk-<version>-<platform>.zip`: the archives of the bundle (see below).
3. The archive of the platform on the [releases page of the SDK](https://github.com/dxFeed/dxfeed-graal-native-sdk/releases).

The version and the SHA-256 of the release archives are pinned in
[cmake/DxFeedGraalNativeSdkVersion.cmake](cmake/DxFeedGraalNativeSdkVersion.cmake), and the archives of 2 and 3 are
checked against them. `-DDXFEED_GRAAL_NATIVE_SDK_VERSION=<version>` takes another release, without a check unless you
add its SHA-256 there. An unpacked archive is used as it is with the standard variable of FetchContent:
`-DFETCHCONTENT_SOURCE_DIR_DXFEEDGRAALNATIVESDK=<the directory>`.

To get the SDK the same way in your project, copy the two files of `cmake/`, `include()` the first one and link your
target with `DxFeedGraalNativeSdk`.

## The bundle

The bundle is a zip of the sources with the SDK archives of Windows x64 and Linux x64 in `third_party/`: it builds
without network access, as above. The releases of this repository have it as an asset. To make one:

```sh
cmake -P scripts/make-bundle.cmake
```

It downloads the two archives (or takes them from `-DSDK_ARCHIVE_DIR=<dir>`), checks their SHA-256 and writes
`dist/mdapi-graal-tape-sample-sdk-<version>.zip`. The header of the script lists its options.

## CI

[.github/workflows/build.yml](.github/workflows/build.yml) builds the sample on Windows x64 and Linux x64, writes a
binary and a text tape and reads them back, makes the bundle and builds it again on both systems with the downloads
pointed at a host that does not exist. A tag `v*` publishes the bundle as an asset of its GitHub release.

## License

[MPL-2.0](LICENSE).
