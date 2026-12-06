# mdapi-graal-tape-sample: how to run it

This directory is a binary bundle of [mdapi-graal-tape-sample](https://github.com/dxFeed/mdapi-graal-tape-sample), a
small program that writes a QD tape with the tape writer of the
[dxFeed Graal Native SDK](https://github.com/dxFeed/dxfeed-graal-native-sdk) and reads it back. Nothing has to be built
or installed: unpack the bundle and run the program.

## What is in the bundle

| File                                                                 | What it is                                                                           |
|----------------------------------------------------------------------|--------------------------------------------------------------------------------------|
| `TapeSample` (`TapeSample.exe` on Windows)                           | the program                                                                          |
| `libDxFeedGraalNativeSdk.so`, `.dylib` or `DxFeedGraalNativeSdk.dll` | the library of the SDK: the program loads it from its own directory                  |
| `msvcp140.dll`, `vcruntime140.dll`, ... (Windows only)               | the Visual C++ runtime, so that the Visual C++ Redistributable need not be installed |
| `README.md`                                                          | this text                                                                            |
| `LICENSE`, `LICENSE-dxfeed-graal-native-sdk`                         | the licenses of the sample and of the SDK (both MPL-2.0)                             |

Keep the files together: the program does not start without the library next to it. The directory may be moved or
copied anywhere as a whole.

## Requirements

| Bundle          | System                                                                  | Run by the CI on                          |
|-----------------|-------------------------------------------------------------------------|-------------------------------------------|
| `amd64-windows` | Windows 10 or newer, x64                                                | Windows Server 2022 Core (a container)    |
| `amd64-linux`   | Linux x64 with glibc 2.17 or newer (CentOS 7 and newer) and zlib        | CentOS 7 (a container), Ubuntu 24.04      |
| `aarch64-linux` | Linux arm64 with glibc 2.17 or newer and zlib                           | CentOS 7 (a container)                    |
| `x86_64-osx`    | macOS 11 or newer on an Intel Mac                                       | macOS 15                                  |
| `aarch64-osx`   | macOS 14 or newer on Apple silicon                                      | macOS 15                                  |

The systems are what the program and the library are built for; the CI runs each bundle on the systems of the last
column.

zlib is installed on almost every Linux system; if the program says that `libz.so.1` is missing, install the package
`zlib` (RHEL, CentOS, Fedora: `sudo dnf install zlib`) or `zlib1g` (Debian, Ubuntu: `sudo apt install zlib1g`).

## Run it

Windows (PowerShell):

```powershell
Expand-Archive mdapi-graal-tape-sample-<version>-amd64-windows.zip -DestinationPath .
cd mdapi-graal-tape-sample-<version>-amd64-windows
.\TapeSample.exe --verify
```

If Windows refuses to run a file that came from the internet, unblock the files of the directory once:
`Get-ChildItem -Recurse | Unblock-File`.

Linux:

```sh
unzip mdapi-graal-tape-sample-<version>-amd64-linux.zip
cd mdapi-graal-tape-sample-<version>-amd64-linux
./TapeSample --verify
```

If a tool unpacked the zip without the permissions of the files, make the program executable: `chmod +x TapeSample`.

macOS:

```sh
unzip mdapi-graal-tape-sample-<version>-aarch64-osx.zip
cd mdapi-graal-tape-sample-<version>-aarch64-osx
xattr -dr com.apple.quarantine .
./TapeSample --verify
```

The program and the library are not signed by Apple. A browser marks the downloaded zip as quarantined, and macOS then
refuses to open them ("cannot be opened because the developer cannot be verified"); `xattr` removes the mark from the
files of the directory. A zip downloaded with `curl` has no such mark.

The run writes `quotes.qds` (1000000 Quote records of 100 symbols) in the current directory, reads it back through the
feed of the SDK and compares every record:

```text
Wrote 1000000 Quote records of 100 symbols to quotes.qds (binary, 47380202 bytes) in 0.24 s, 4099042 records/s
...
Read back 1000000 Quote events through the feed of the SDK: all 1000000 records match
```

The lines between them are the log of QD in the feed that reads the tape back; its warnings about the `TICKER_DATA` and
`HISTORY_DATA` messages are expected. The rate includes generating the records and rounding their prices and sizes from
doubles, so the writer alone is faster (see the
[README of the sources](https://github.com/dxFeed/mdapi-graal-tape-sample#build-and-run)). The program exits with 0 when
the tape is written (and, with `--verify`, read back unchanged), 1 on an error and 2 on a wrong option.

## Options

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

For example, a text tape of 10000 records that is easy to look at:

```sh
./TapeSample --format text --records 10000 quotes.txt
```

Any QD or dxFeed tool reads the tape, e.g. the `dump` tool of [QD](https://github.com/devexperts/QD):
`java -cp "<the QD jars>" com.devexperts.qd.tools.Tools dump "file:quotes.qds[speed=max]"`.

## The sources

The sources, how the program uses the tape writer and how to build it are in the
[repository](https://github.com/dxFeed/mdapi-graal-tape-sample). Each release also has a source bundle,
`mdapi-graal-tape-sample-<version>-sources.zip`, that builds on every platform above without network access.
