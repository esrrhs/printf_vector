# printf_vector

[![License](https://img.shields.io/github/license/esrrhs/printf_vector)](https://github.com/esrrhs/printf_vector)
[![Language](https://img.shields.io/github/languages/top/esrrhs/printf_vector)](https://github.com/esrrhs/printf_vector)
[![Release](https://img.shields.io/github/v/release/esrrhs/printf_vector)](https://github.com/esrrhs/printf_vector/releases)
[![Build Status](https://github.com/esrrhs/printf_vector/actions/workflows/cmake.yml/badge.svg?branch=master)](https://github.com/esrrhs/printf_vector/actions)

[English](README.md) | [中文说明](README_CN.md)

类似 libc `printf` 的 C++ 格式化库，但支持用 vector（或自定义输入）传参。纯头文件，开箱即用。

基于 [eyalroz/printf](https://github.com/eyalroz/printf) 改造，增加 vector 风格参数包支持。

## 特性

* C++ 纯头文件（`include/printf_vector.h`）
* 底层使用 `std::snprintf`
* 独立 `printf_vector` 命名空间
* 通过 `input_interface` 支持 vector / 自定义输入
* 提供 `printfv`、`snprintfv`、`format`

## 环境要求

* C++11 及以上
* CMake 3.12+（用于示例与 CI 构建）

## 构建示例与测试

```bash
./build.sh
# 或者
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

单元测试在 `test.cpp`（C++11，无额外依赖），默认会参与构建。`ctest` 会同时跑示例程序和单元测试；也可以直接运行 `./build/printf_vector_tests`，或用 `-DPRINTF_VECTOR_BUILD_TESTS=OFF` / `-DPRINTF_VECTOR_BUILD_EXAMPLE=OFF` 关闭。示例和测试目标会打开编译告警。在 GCC/Clang 上可用 `-DPRINTF_VECTOR_SANITIZERS=ON` 打开 AddressSanitizer 与 UndefinedBehaviorSanitizer（Linux CI 的 sanitizer 任务会用到）。

## 使用方法

将 `include/printf_vector.h` 拷入工程，链接 CMake `INTERFACE` 目标 `printf_vector`，或安装后使用 `find_package(printf_vector)`：

```bash
cmake --install build --prefix /your/prefix
# 在其他工程中：
# find_package(printf_vector REQUIRED)
# target_link_libraries(app PRIVATE printf_vector::printf_vector)
```

`vector_input::add` 支持 `int`、`long long`、`unsigned int` / `unsigned long` / `unsigned long long`（`size_t` 走这些重载）、`double`、`const char*`（可带或不带显式长度）、`std::string`、`void*`。空的 `const char*` 会存成空字符串指针，`%s` 输出 `(null)`；空字符串仍然是空串。`nullptr` 在字符串和指针之间有歧义，需要显式转成 `const char*` 或 `void*`。

示例见 [main.cpp](./main.cpp)：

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

典型输出：

```text
Hello, World! int=1 float=2.200000 string=333 pointer=0x4 short-string=55 width-int=    6 short-float=1.12
```

也支持：

```cpp
char buffer[1024];
printf_vector::snprintfv(buffer, sizeof(buffer), fmt, &input);

auto str = printf_vector::format(fmt, &input);
```


## 格式语法

每个完整的转换说明符都会交给 `std::snprintf` 处理。当前支持：

* 转换符：`d`、`i`、`u`、`x`、`X`、`o`、`b`、`f`、`F`、`e`、`E`、`g`、`G`、`c`、`s`、`p`、`%`
* 标志：`-`、`+`、空格、`#`、`0`
* 宽度：十进制整数或 `*`
* 精度：`.` 后跟十进制整数或 `*`
* 长度修饰符：`hh`、`h`、`l`、`ll`、`j`、`z`、`t`，以及 MSVC 风格的 `I8`、`I16`、`I32`、`I64`

`*` 宽度/精度和转换参数按顺序从输入包中取出。`b` 与 `I*` 会按原样转发给 C 库：`b` 仅在 C 库支持时输出二进制，`I32`/`I64` 主要面向 MSVC。

## 约定

若格式字符串在说明符中途结束（末尾的 `%`，或不完整的宽度、精度、长度修饰符，例如 `%5`、`%.3`、`%I16`），参数不足，或 `vector_input` 中存的类型与转换不符（包括 `*` 宽度/精度拿到非整数），库会保留已经写出的字面量前缀，不会虚构参数（例如写成 0），并在该处停止。`format()` 返回这段前缀；`printfv` 和 `snprintfv` 返回 `-1`。

`format` 或 `args` 为空指针时不会崩溃：`format()` 返回空串；`printfv` 和 `snprintfv` 返回 `-1`。若 `snprintfv` 的缓冲区非空且 `n > 0`，仍会写入 NUL 终止符。

不认识的转换符（例如 `%q`、`%a`、`%n`）以及 `%1$d` 这类位置参数不会实现：会原样保留说明符文本（含 `%`、标志、宽度、精度、长度修饰符），且不消耗转换参数。

空指针的 `%s` 输出 `(null)`，空指针的 `%p` 输出 `(nil)`（glibc 风格）。宽度、精度和标志会对这些固定文本生效；不加修饰时的结果仍是 `(null)` 和 `(nil)`。

`snprintfv` 遵循 libc `snprintf` 约定：当 `n > 0` 时最多写入 `n-1` 个字符，并始终补上 NUL 终止符；当 `n == 0`（包括缓冲区为空指针）时不写入任何内容；成功时返回值是未被截断的长度（不含结尾 NUL）。

## 发布说明

GitHub Release 会监视 `include/printf_vector.h` 中的 `PRINTF_VECTOR_VERSION`。在 `master` 上修改该版本号即可自动打 tag 并发布头文件包。

## 许可证

[MIT](LICENSE)
