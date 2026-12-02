
## Compiling From Sources

### Configure

See [REQUIREMENTS.md](REQUIREMENTS.md) for the complete list of dependencies.

Configure with the default settings:

    test -f configure || autoreconf -iv
    ./configure
    make

Configure with non-standard settings:

asn1c-specific ./configure options include:

  Option                 | Description
------------------------ | ---------------------------------------------------
  --enable-ASN_DEBUG     | produce debug log during `make check` testing
  --enable-code-coverage | whether to enable code coverage support
  --enable-Werror        | abort compilation after any C compiler warning
  --enable-test-Werror   | abort compiling tests after any C compiler warning
  --enable-test-32bit    | enable tests for 32-bit compatibility
  --disable-test-ubsan   | disable Undefined Behavior Sanitizer for tests
  --disable-test-asan    | disable Address Sanitizer for tests
  --enable-test-fuzzer   | enable LLVM LibFuzzer for randomized testing

invoke `./configure --help` for details.

### Build

Build the libraries and the compiler:

    make

Ensure asn1c is still behaving well after compiling on your platform:

    make check

### Install

Install the compiler into a standard location:

    make install
    # Use ./configure --prefix to override install location.

Display the `asn1c` manual page:

    man asn1c

### Windows (MSYS2, mingw-w64)

The compiler (`asn1c.exe`, `enber.exe`, `unber.exe`) builds as a native
64-bit Windows program with the mingw-w64 toolchain of
[MSYS2](https://www.msys2.org/). In an MSYS2 UCRT64 shell (CLANG64, with `mingw-w64-clang-x86_64-clang` and
`CC=clang`, works the same; a MINGW64 shell also builds, but MSYS2 has
deprecated it and CI no longer runs it):

    pacman -S --needed make autoconf automake libtool bison flex diffutils \
        mingw-w64-ucrt-x86_64-gcc
    autoreconf -fi
    ./configure
    make

The repository carries a `.gitattributes` that fixes line endings to LF, so
a plain `git clone` is enough (if you set `core.autocrlf` to `true` yourself,
turn it off: the build scripts and the test data need LF). `asn1c.exe` writes
LF and copies the skeleton files byte for byte. Give `-S`, `-D` and `-Fgo=`
paths with `/` or `\`. Without `-S` the skeletons are looked for next to the
program (`../share/asn1c`, or `../skeletons` in a build tree).

The code asn1c generates compiles and runs with the same toolchain
(`gcc -std=gnu99 -D__USE_MINGW_ANSI_STDIO=1`, UCRT64 recommended; CLANG64 with clang is tested too). On
Windows `long` is 32 bits, but the generated C keeps INTEGER values and
constants in 64-bit types, so schemas with bounds, `DEFAULT` or `ENUMERATED`
values outside the 32-bit range work (KNOWN-ISSUES 76 in
`libasn1compiler_go/KNOWN-ISSUES.md`, fixed). The Go backend is supported on
Windows as well: install the native Windows Go toolchain, put it on the MSYS2 `PATH`,
and use `CGO_ENABLED=1` with the UCRT64 `gcc` as `CC`; the Go test scripts in
`libasn1compiler_go/tests` run from the MSYS2 shell (only the `go test -asan`
pass is Linux-only and is skipped there). Both are validated by Windows CI jobs.
On Windows `asn_time2GT()` and `asn_time2UT()` take a `struct tm` as GMT,
there being no `tm_gmtoff` (KNOWN-ISSUES 87, fixed). For local time use
`asn_time2GT_gmtoff()` / `asn_time2UT_gmtoff()` with an explicit offset, and
`asn_GT2time_gmtoff()` / `asn_UT2time_gmtoff()` to get that offset; they behave
the same on every platform (KNOWN-ISSUES 90, fixed). One difference remains: with
`as_gmt = 0`, dates before 1970 or after 3000 use the zone's standard offset
without DST rules on Windows.

## Quick Usage Guide

For a usage guide and more information please refer to:

 * the [README.md](README.md) file
 * the asn1c manual page `man asn1c`
 * the included quick start PDF [doc/asn1c-quick.pdf](doc/asn1c-quick.pdf)
 * the comprehensive usage documentation [doc/asn1c-usage.pdf](doc/asn1c-usage.pdf)

In case of any difficulties with installing the compiler, consider using
the Online ASN.1 Compiler at http://lionet.info/asn1c.

-- 
Lev Walkin
vlm@lionet.info
