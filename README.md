# printf_vector

[![License](https://img.shields.io/github/license/esrrhs/printf_vector)](https://github.com/esrrhs/printf_vector)
[![Language](https://img.shields.io/github/languages/top/esrrhs/printf_vector)](https://github.com/esrrhs/printf_vector)
[![Release](https://img.shields.io/github/v/release/esrrhs/printf_vector)](https://github.com/esrrhs/printf_vector/releases)
[![Build Status](https://github.com/esrrhs/printf_vector/actions/workflows/cmake.yml/badge.svg?branch=master)](https://github.com/esrrhs/printf_vector/actions)

[English](README.md) | [中文说明](README_CN.md)

Header-only C++ `printf`-style formatting with vector (or custom) input arguments.

Modified from [eyalroz/printf](https://github.com/eyalroz/printf) to support vector-style argument packs.

## Features

* C++ header-only (`include/printf_vector.h`)
* Uses `std::snprintf` under the hood
* Dedicated `printf_vector` namespace
* Vector / custom input via `input_interface`
* APIs: `printfv`, `snprintfv`, `format`

## Requirements

* C++11 or later
* CMake 3.12+ (for the example / CI build)

## Build example and tests

```bash
./build.sh
# or
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Unit tests are in `test.cpp` (C++11, no extra dependencies) and are built by default. `ctest` runs them together with the example. You can also run `./build/printf_vector_tests` directly, or pass `-DPRINTF_VECTOR_BUILD_TESTS=OFF` / `-DPRINTF_VECTOR_BUILD_EXAMPLE=OFF`.

## Usage

Drop `include/printf_vector.h` into your project, or link the CMake `INTERFACE` target `printf_vector`.

Example (see [main.cpp](./main.cpp)):

```cpp
printf_vector::vector_input input;
input.add(1);
input.add(2.2f);
input.add("333", std::strlen("333"));
input.add((void *) 0x4);
input.add(2);
input.add("55555", std::strlen("55555"));
input.add(5);
input.add(6);
input.add(1.12345);

const char *fmt = "Hello, World! int=%d float=%f string=%s pointer=%p short-string=%.*s width-int=%*d short-float=%.2f\n";
printf_vector::printfv(fmt, &input);
```

Typical output:

```text
Hello, World! int=1 float=2.200000 string=333 pointer=0x4 short-string=55 width-int=    6 short-float=1.12
```

Also available:

```cpp
char buffer[1024];
printf_vector::snprintfv(buffer, sizeof(buffer), fmt, &input);

auto str = printf_vector::format(fmt, &input);
```


## Format syntax

Each complete conversion is forwarded to `std::snprintf`. Supported syntax:

* Conversions: `d`, `i`, `u`, `x`, `X`, `o`, `b`, `f`, `F`, `e`, `E`, `g`, `G`, `c`, `s`, `p`, `%`
* Flags: `-`, `+`, space, `#`, `0`
* Width: a decimal integer or `*`
* Precision: `.` followed by a decimal integer or `*`
* Length modifiers: `hh`, `h`, `l`, `ll`, `j`, `z`, `t`, and MSVC-style `I8`, `I16`, `I32`, `I64`

`*` width/precision values and the conversion argument are taken from the input pack in order. `b` and the `I*` modifiers are forwarded to the C library as written: `b` is binary output where the C library supports it, and `I32`/`I64` are intended for MSVC.

## Contracts

If the format string is truncated mid-specifier (a trailing `%`, or an incomplete width, precision, or length modifier such as `%5`, `%.3`, or `%I16`), or an argument is missing, the library keeps the literal text already written, does not invent a value, and stops. `format()` returns that prefix; `printfv` and `snprintfv` return `-1`.

`snprintfv` follows the libc `snprintf` contract: when `n > 0` it writes at most `n-1` characters and always NUL-terminates; when `n == 0` (including a null buffer) it writes nothing; on success the return value is the untruncated length, excluding the terminating NUL.

## Release

GitHub Release watches `PRINTF_VECTOR_VERSION` in `include/printf_vector.h`. Bump that string on `master` to publish a tagged release with the header package.

## License

[MIT](LICENSE)
