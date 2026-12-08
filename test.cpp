// Unit tests for printf_vector. No third-party test framework.
//
// Build and run from the repository root (C++11, no extra dependencies):
//   cmake -S . -B build && cmake --build build --parallel
//   ctest --test-dir build --output-on-failure
//   # or: ./build/printf_vector_tests
// Disable with -DPRINTF_VECTOR_BUILD_TESTS=OFF.

#include <climits>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "printf_vector.h"

namespace {

int g_passed = 0;
int g_failed = 0;

std::string escape(const std::string &s) {
    std::string out;
    out.reserve(s.size() * 2);
    for (std::size_t i = 0; i < s.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        switch (c) {
            case '\n':
                out += "\\n";
                break;
            case '\r':
                out += "\\r";
                break;
            case '\t':
                out += "\\t";
                break;
            case '\\':
                out += "\\\\";
                break;
            case '"':
                out += "\\\"";
                break;
            case '\0':
                out += "\\0";
                break;
            default:
                if (c < 0x20 || c >= 0x7f) {
                    char buf[8];
                    std::snprintf(buf, sizeof(buf), "\\x%02x", c);
                    out += buf;
                } else {
                    out += static_cast<char>(c);
                }
                break;
        }
    }
    return out;
}

void check_eq_str(const std::string &got, const std::string &want, const char *expr,
                  const char *file, int line) {
    if (got == want) {
        ++g_passed;
        return;
    }
    ++g_failed;
    std::fprintf(stderr,
                 "FAIL %s:%d: %s\n  got  \"%s\" (len=%zu)\n  want \"%s\" (len=%zu)\n",
                 file, line, expr, escape(got).c_str(), got.size(), escape(want).c_str(),
                 want.size());
}

void check_eq_int(long long got, long long want, const char *expr, const char *file, int line) {
    if (got == want) {
        ++g_passed;
        return;
    }
    ++g_failed;
    std::fprintf(stderr, "FAIL %s:%d: %s\n  got  %lld\n  want %lld\n", file, line, expr, got,
                 want);
}

void check_true(bool cond, const char *expr, const char *file, int line) {
    if (cond) {
        ++g_passed;
        return;
    }
    ++g_failed;
    std::fprintf(stderr, "FAIL %s:%d: %s\n", file, line, expr);
}

#define CHECK(cond) check_true(static_cast<bool>(cond), #cond, __FILE__, __LINE__)
#define CHECK_STR_EQ(got, want) \
    check_eq_str((got), std::string(want), #got " == " #want, __FILE__, __LINE__)
#define CHECK_INT_EQ(got, want) check_eq_int((got), (want), #got " == " #want, __FILE__, __LINE__)

std::string libc_printf(const char *fmt, int v) {
    const int sz = std::snprintf(nullptr, 0, fmt, v);
    if (sz < 0) {
        return std::string();
    }
    std::string out(static_cast<std::size_t>(sz), '\0');
    std::snprintf(&out[0], out.size() + 1, fmt, v);
    return out;
}

std::string libc_printf(const char *fmt, long long v) {
    const int sz = std::snprintf(nullptr, 0, fmt, v);
    if (sz < 0) {
        return std::string();
    }
    std::string out(static_cast<std::size_t>(sz), '\0');
    std::snprintf(&out[0], out.size() + 1, fmt, v);
    return out;
}

std::string libc_printf(const char *fmt, unsigned long long v) {
    const int sz = std::snprintf(nullptr, 0, fmt, v);
    if (sz < 0) {
        return std::string();
    }
    std::string out(static_cast<std::size_t>(sz), '\0');
    std::snprintf(&out[0], out.size() + 1, fmt, v);
    return out;
}

std::string libc_printf(const char *fmt, double v) {
    const int sz = std::snprintf(nullptr, 0, fmt, v);
    if (sz < 0) {
        return std::string();
    }
    std::string out(static_cast<std::size_t>(sz), '\0');
    std::snprintf(&out[0], out.size() + 1, fmt, v);
    return out;
}

std::string libc_printf(const char *fmt, const char *v) {
    const int sz = std::snprintf(nullptr, 0, fmt, v);
    if (sz < 0) {
        return std::string();
    }
    std::string out(static_cast<std::size_t>(sz), '\0');
    std::snprintf(&out[0], out.size() + 1, fmt, v);
    return out;
}

std::string libc_printf(const char *fmt, const void *v) {
    const int sz = std::snprintf(nullptr, 0, fmt, v);
    if (sz < 0) {
        return std::string();
    }
    std::string out(static_cast<std::size_t>(sz), '\0');
    std::snprintf(&out[0], out.size() + 1, fmt, v);
    return out;
}


template <typename T>
std::string libc_snprintf(const char *fmt, T v) {
    const int sz = std::snprintf(nullptr, 0, fmt, v);
    if (sz < 0) {
        return std::string();
    }
    std::string out(static_cast<std::size_t>(sz), '\0');
    std::snprintf(&out[0], out.size() + 1, fmt, v);
    return out;
}

std::string format_int(const char *fmt, int v) {
    printf_vector::vector_input in;
    in.add(v);
    return printf_vector::format(fmt, &in);
}

std::string format_ll(const char *fmt, long long v) {
    printf_vector::vector_input in;
    in.add(v);
    return printf_vector::format(fmt, &in);
}

std::string format_dbl(const char *fmt, double v) {
    printf_vector::vector_input in;
    in.add(v);
    return printf_vector::format(fmt, &in);
}

std::string format_str(const char *fmt, const char *s) {
    printf_vector::vector_input in;
    in.add(s, std::strlen(s));
    return printf_vector::format(fmt, &in);
}

std::string format_str(const char *fmt, const char *s, std::size_t len) {
    printf_vector::vector_input in;
    in.add(s, len);
    return printf_vector::format(fmt, &in);
}

std::string format_ptr(const char *fmt, void *p) {
    printf_vector::vector_input in;
    in.add(p);
    return printf_vector::format(fmt, &in);
}

class null_string_input : public printf_vector::input_interface {
public:
    virtual void reset_index() {}

    virtual long long get_int(int &err) {
        err = -1;
        return 0;
    }

    virtual double get_double(int &err) {
        err = -1;
        return 0;
    }

    virtual const char *get_string(int &err) {
        (void) err;
        return 0;
    }

    virtual void *get_pointer(int &err) {
        err = -1;
        return 0;
    }
};

// --- Empty input / empty format / literals ---------------------------------

void test_empty_format_and_literals() {
    printf_vector::vector_input empty;

    CHECK_STR_EQ(printf_vector::format("", &empty), "");
    CHECK_STR_EQ(printf_vector::format("hello", &empty), "hello");
    CHECK_STR_EQ(printf_vector::format("hello world", &empty), "hello world");
    CHECK_STR_EQ(printf_vector::format("line1\nline2\t!", &empty), "line1\nline2\t!");
    CHECK_STR_EQ(printf_vector::format("100%% sure", &empty), "100% sure");
    CHECK_STR_EQ(printf_vector::format("%%", &empty), "%");
    CHECK_STR_EQ(printf_vector::format("%%%%", &empty), "%%");
    CHECK_STR_EQ(printf_vector::format("%%d", &empty), "%d");
}

// --- Single argument, typical types ----------------------------------------

void test_single_int_formats() {
    CHECK_STR_EQ(format_int("%d", 0), "0");
    CHECK_STR_EQ(format_int("%d", 42), "42");
    CHECK_STR_EQ(format_int("%d", -42), "-42");
    CHECK_STR_EQ(format_int("%i", 42), "42");
    CHECK_STR_EQ(format_int("%u", 42), "42");
    CHECK_STR_EQ(format_int("%x", 255), "ff");
    CHECK_STR_EQ(format_int("%X", 255), "FF");
    CHECK_STR_EQ(format_int("%o", 8), "10");
    CHECK_STR_EQ(format_int("%d", INT_MAX), libc_printf("%d", INT_MAX));
    CHECK_STR_EQ(format_int("%d", INT_MIN), libc_printf("%d", INT_MIN));
}

void test_single_long_long_formats() {
    const long long big = 1234567890123LL;
    CHECK_STR_EQ(format_ll("%lld", 0LL), "0");
    CHECK_STR_EQ(format_ll("%lld", big), "1234567890123");
    CHECK_STR_EQ(format_ll("%lld", -big), "-1234567890123");
    CHECK_STR_EQ(format_ll("%llu", 42LL), "42");
    CHECK_STR_EQ(format_ll("%llx", 0xffLL), "ff");
    CHECK_STR_EQ(format_ll("%lld", LLONG_MAX), libc_printf("%lld", LLONG_MAX));
    CHECK_STR_EQ(format_ll("%lld", LLONG_MIN), libc_printf("%lld", LLONG_MIN));
}

void test_single_double_formats() {
    const double v = 2.5;
    CHECK_STR_EQ(format_dbl("%f", v), libc_printf("%f", v));
    CHECK_STR_EQ(format_dbl("%F", v), libc_printf("%F", v));
    CHECK_STR_EQ(format_dbl("%e", v), libc_printf("%e", v));
    CHECK_STR_EQ(format_dbl("%E", v), libc_printf("%E", v));
    CHECK_STR_EQ(format_dbl("%g", v), libc_printf("%g", v));
    CHECK_STR_EQ(format_dbl("%G", v), libc_printf("%G", v));
    CHECK_STR_EQ(format_dbl("%f", 0.0), libc_printf("%f", 0.0));
    CHECK_STR_EQ(format_dbl("%f", -1.5), libc_printf("%f", -1.5));
}

void test_single_char_string_pointer() {
    CHECK_STR_EQ(format_int("%c", 65), "A");
    CHECK_STR_EQ(format_int("%c", 'z'), "z");

    CHECK_STR_EQ(format_str("%s", "hello"), "hello");
    CHECK_STR_EQ(format_str("%s", ""), "");

    int sentinel = 0;
    void *p = &sentinel;
    CHECK_STR_EQ(format_ptr("%p", p), libc_printf("%p", static_cast<const void *>(p)));
    CHECK_STR_EQ(format_ptr("%p", static_cast<void *>(0)), "(nil)");
}

// --- Width, precision, and * arguments -------------------------------------

void test_width_and_precision() {
    CHECK_STR_EQ(format_int("%5d", 42), "   42");
    CHECK_STR_EQ(format_int("%05d", 42), "00042");
    CHECK_STR_EQ(format_int("%.5d", 42), "00042");
    CHECK_STR_EQ(format_int("%8.5d", 42), "   00042");

    CHECK_STR_EQ(format_dbl("%.2f", 1.12345), libc_printf("%.2f", 1.12345));
    CHECK_STR_EQ(format_dbl("%.0f", 1.8), libc_printf("%.0f", 1.8));
    CHECK_STR_EQ(format_dbl("%8.2f", 1.5), libc_printf("%8.2f", 1.5));

    CHECK_STR_EQ(format_str("%.3s", "abcdef"), "abc");
    CHECK_STR_EQ(format_str("%5s", "ab"), "   ab");
    CHECK_STR_EQ(format_str("%-5s", "ab"), "ab   ");
    CHECK_STR_EQ(format_str("%.0s", "abc"), "");
}

void test_star_width_and_precision() {
    {
        printf_vector::vector_input in;
        in.add(5);
        in.add(6);
        CHECK_STR_EQ(printf_vector::format("%*d", &in), "    6");
    }
    {
        printf_vector::vector_input in;
        in.add(2);
        in.add("55555", std::strlen("55555"));
        CHECK_STR_EQ(printf_vector::format("%.*s", &in), "55");
    }
    {
        printf_vector::vector_input in;
        in.add(8);
        in.add(2);
        in.add(1.5);
        CHECK_STR_EQ(printf_vector::format("%*.*f", &in), libc_printf("%8.2f", 1.5));
    }
    {
        printf_vector::vector_input in;
        in.add(5);
        in.add(2);
        in.add("xyz", 3);
        CHECK_STR_EQ(printf_vector::format("%*.*s", &in), "   xy");
    }
}

// --- Flags (parsed as part of a printf specifier, then forwarded to snprintf)

void test_flags() {
    CHECK_STR_EQ(format_int("%-5d", 42), "42   ");
    CHECK_STR_EQ(format_int("%+d", 42), "+42");
    CHECK_STR_EQ(format_int("%+d", -42), "-42");
    CHECK_STR_EQ(format_int("% d", 42), " 42");
    CHECK_STR_EQ(format_int("% d", -42), "-42");
    CHECK_STR_EQ(format_int("%#x", 0x1a), "0x1a");
    CHECK_STR_EQ(format_int("%#X", 0x1a), "0X1A");
    CHECK_STR_EQ(format_int("%#o", 8), "010");
    CHECK_STR_EQ(format_int("%-+5d", 42), "+42  ");
    CHECK_STR_EQ(format_int("%#08x", 0x1a), "0x00001a");
}

// --- Special strings -------------------------------------------------------

void test_special_strings() {
    CHECK_STR_EQ(format_str("%s", ""), "");
    CHECK_STR_EQ(format_str("msg=%s", "100% ready"), "msg=100% ready");
    CHECK_STR_EQ(format_str("%s", "say \"hi\""), "say \"hi\"");
    CHECK_STR_EQ(format_str("%s", "a\\b"), "a\\b");
    CHECK_STR_EQ(format_str("%s", "line1\nline2"), "line1\nline2");
    CHECK_STR_EQ(format_str("%s", "col1\tcol2"), "col1\tcol2");
    CHECK_STR_EQ(format_str("%s", "你好"), "你好");

    // add() uses the explicit length, not strlen, so a prefix can be stored.
    CHECK_STR_EQ(format_str("%s", "hello", 3), "hel");

    // %s stops at an embedded NUL, matching libc printf.
    const char embedded[] = {'a', '\0', 'b'};
    CHECK_STR_EQ(format_str("%s", embedded, 3), "a");

    const std::string long_str(4096, 'x');
    CHECK_STR_EQ(format_str("%s", long_str.c_str(), long_str.size()), long_str);
}

// --- Mixed arguments, reuse, extra args ------------------------------------

void test_mixed_and_reset() {
    printf_vector::vector_input in;
    in.add(1);
    in.add(2.2);
    in.add("333", std::strlen("333"));

    const std::string first = printf_vector::format("int=%d float=%f string=%s", &in);
    CHECK_STR_EQ(first, std::string("int=1 float=") + libc_printf("%f", 2.2) + " string=333");

    // Without reset_index the pack is exhausted, so a second format cannot
    // reasonably invent values for %d. Only the literal prefix should remain.
    CHECK_STR_EQ(printf_vector::format("again=%d", &in), "again=");

    in.reset_index();
    CHECK_STR_EQ(printf_vector::format("int=%d", &in), "int=1");

    in.reset_index();
    const std::string again = printf_vector::format("int=%d float=%f string=%s", &in);
    CHECK_STR_EQ(again, first);
}

void test_extra_args_ignored() {
    printf_vector::vector_input in;
    in.add(1);
    in.add(2);
    in.add(3);
    CHECK_STR_EQ(printf_vector::format("%d", &in), "1");
    CHECK_STR_EQ(printf_vector::format("only-literal", &in), "only-literal");
}

void test_readme_example() {
    printf_vector::vector_input in;
    in.add(1);
    in.add(2.2f);
    in.add("333", std::strlen("333"));
    in.add((void *) 0x4);
    in.add(2);
    in.add("55555", std::strlen("55555"));
    in.add(5);
    in.add(6);
    in.add(1.12345);

    const char *fmt =
            "Hello, World! int=%d float=%f string=%s pointer=%p short-string=%.*s width-int=%*d short-float=%.2f\n";

    char want[256];
    std::snprintf(want, sizeof(want), fmt, 1, static_cast<double>(2.2f), "333", (void *) 0x4, 2,
                  "55555", 5, 6, 1.12345);
    CHECK_STR_EQ(printf_vector::format(fmt, &in), want);
}

void test_percent_and_trailing() {
    printf_vector::vector_input in;
    in.add(7);
    CHECK_STR_EQ(printf_vector::format("%% %d %%", &in), "% 7 %");

    printf_vector::vector_input empty;
    // A dangling '%' or truncated specifier must stop at NUL without reading past it.
    CHECK_STR_EQ(printf_vector::format("hello%", &empty), "hello");
    CHECK_STR_EQ(printf_vector::format("%", &empty), "");
    CHECK_STR_EQ(printf_vector::format("hello%5", &empty), "hello");
    CHECK_STR_EQ(printf_vector::format("hello%.3", &empty), "hello");
    CHECK_STR_EQ(printf_vector::format("hello%I16", &empty), "hello");
    CHECK_STR_EQ(printf_vector::format("hello%hh", &empty), "hello");
    CHECK_STR_EQ(printf_vector::format("hello%h", &empty), "hello");
    CHECK_STR_EQ(printf_vector::format("hello%l", &empty), "hello");
    CHECK_STR_EQ(printf_vector::format("hello%ll", &empty), "hello");
    CHECK_STR_EQ(printf_vector::format("hello%j", &empty), "hello");
    CHECK_STR_EQ(printf_vector::format("hello%z", &empty), "hello");
    CHECK_STR_EQ(printf_vector::format("hello%t", &empty), "hello");
    CHECK_STR_EQ(printf_vector::format("hello%I8", &empty), "hello");
    CHECK_STR_EQ(printf_vector::format("hello%I32", &empty), "hello");
    CHECK_STR_EQ(printf_vector::format("hello%I64", &empty), "hello");

    char buf[16];
    CHECK_INT_EQ(printf_vector::snprintfv(buf, sizeof(buf), "hello%5", &empty), -1);
    CHECK_STR_EQ(std::string(buf), "hello");
    CHECK_INT_EQ(printf_vector::snprintfv(buf, sizeof(buf), "hello%.3", &empty), -1);
    CHECK_STR_EQ(std::string(buf), "hello");
    CHECK_INT_EQ(printf_vector::snprintfv(buf, sizeof(buf), "hello%I16", &empty), -1);
    CHECK_STR_EQ(std::string(buf), "hello");
    CHECK_INT_EQ(printf_vector::snprintfv(buf, sizeof(buf), "hello%ll", &empty), -1);
    CHECK_STR_EQ(std::string(buf), "hello");
    CHECK_INT_EQ(printf_vector::snprintfv(buf, sizeof(buf), "hello%I64", &empty), -1);
    CHECK_STR_EQ(std::string(buf), "hello");
}


// --- Length modifiers ------------------------------------------------------
// The parser already accepts hh, h, l, ll, j, z, t, and MSVC-style
// I8/I16/I32/I64. Each complete specifier is forwarded to std::snprintf
// with a value whose type matches that specifier (after the library's
// usual narrowing). Compare against libc using the same types.

void test_length_modifiers() {
    // hh / h: forwarded as int (default variadic promotion).
    CHECK_STR_EQ(format_int("%hhd", 42), libc_snprintf("%hhd", 42));
    CHECK_STR_EQ(format_int("%hhd", -42), libc_snprintf("%hhd", -42));
    CHECK_STR_EQ(format_int("%hhd", 127), libc_snprintf("%hhd", 127));
    CHECK_STR_EQ(format_int("%hhd", -128), libc_snprintf("%hhd", -128));
    CHECK_STR_EQ(format_int("%hhi", 42), libc_snprintf("%hhi", 42));
    CHECK_STR_EQ(format_int("%hhu", 255), libc_snprintf("%hhu", 255));
    CHECK_STR_EQ(format_int("%hhx", 255), libc_snprintf("%hhx", 255));
    CHECK_STR_EQ(format_int("%hhX", 255), libc_snprintf("%hhX", 255));
    CHECK_STR_EQ(format_int("%hho", 8), libc_snprintf("%hho", 8));

    CHECK_STR_EQ(format_int("%hd", 42), libc_snprintf("%hd", 42));
    CHECK_STR_EQ(format_int("%hd", -42), libc_snprintf("%hd", -42));
    CHECK_STR_EQ(format_int("%hd", 32767), libc_snprintf("%hd", 32767));
    CHECK_STR_EQ(format_int("%hd", -32768), libc_snprintf("%hd", -32768));
    CHECK_STR_EQ(format_int("%hi", 42), libc_snprintf("%hi", 42));
    CHECK_STR_EQ(format_int("%hu", 65535), libc_snprintf("%hu", 65535));
    CHECK_STR_EQ(format_int("%hx", 4095), libc_snprintf("%hx", 4095));
    CHECK_STR_EQ(format_int("%hX", 4095), libc_snprintf("%hX", 4095));

    // l: forwarded as long / unsigned long, with values clamped to long.
    CHECK_STR_EQ(format_ll("%ld", 42LL), libc_snprintf("%ld", 42L));
    CHECK_STR_EQ(format_ll("%ld", -42LL), libc_snprintf("%ld", -42L));
    CHECK_STR_EQ(format_ll("%li", 42LL), libc_snprintf("%li", 42L));
    CHECK_STR_EQ(format_ll("%lu", 42LL), libc_snprintf("%lu", 42UL));
    CHECK_STR_EQ(format_ll("%lx", 0xffLL), libc_snprintf("%lx", 0xffUL));
    CHECK_STR_EQ(format_ll("%lX", 0xffLL), libc_snprintf("%lX", 0xffUL));
    CHECK_STR_EQ(format_ll("%lo", 8LL), libc_snprintf("%lo", 8UL));
    {
        printf_vector::vector_input in;
        in.add(static_cast<long long>(LONG_MAX));
        CHECK_STR_EQ(printf_vector::format("%ld", &in), libc_snprintf("%ld", LONG_MAX));
    }
    {
        printf_vector::vector_input in;
        in.add(static_cast<long long>(LONG_MIN));
        CHECK_STR_EQ(printf_vector::format("%ld", &in), libc_snprintf("%ld", LONG_MIN));
    }
    if (LONG_MAX < LLONG_MAX) {
        printf_vector::vector_input in;
        in.add(LLONG_MAX);
        CHECK_STR_EQ(printf_vector::format("%ld", &in), libc_snprintf("%ld", LONG_MAX));
    }

    // ll siblings (base %lld / %llu / %llx coverage is in
    // test_single_long_long_formats).
    CHECK_STR_EQ(format_ll("%lli", 42LL), libc_snprintf("%lli", 42LL));
    CHECK_STR_EQ(format_ll("%llo", 8LL), libc_snprintf("%llo", 8ULL));

    // j: forwarded as long long / unsigned long long; compare with intmax_t.
    CHECK_STR_EQ(format_ll("%jd", 42LL), libc_snprintf("%jd", static_cast<std::intmax_t>(42)));
    CHECK_STR_EQ(format_ll("%jd", -42LL), libc_snprintf("%jd", static_cast<std::intmax_t>(-42)));
    CHECK_STR_EQ(format_ll("%ji", 42LL), libc_snprintf("%ji", static_cast<std::intmax_t>(42)));
    CHECK_STR_EQ(format_ll("%ju", 42LL), libc_snprintf("%ju", static_cast<std::uintmax_t>(42)));
    CHECK_STR_EQ(format_ll("%jx", 0xffLL), libc_snprintf("%jx", static_cast<std::uintmax_t>(0xff)));
    {
        printf_vector::vector_input in;
        in.add(LLONG_MAX);
        CHECK_STR_EQ(printf_vector::format("%jd", &in),
                     libc_snprintf("%jd", static_cast<std::intmax_t>(LLONG_MAX)));
    }

    // z: the library forwards size_t for both %zu and %zd.
    CHECK_STR_EQ(format_ll("%zu", 42LL), libc_snprintf("%zu", static_cast<std::size_t>(42)));
    CHECK_STR_EQ(format_ll("%zx", 0xffLL), libc_snprintf("%zx", static_cast<std::size_t>(0xff)));
    CHECK_STR_EQ(format_ll("%zX", 0xffLL), libc_snprintf("%zX", static_cast<std::size_t>(0xff)));
    CHECK_STR_EQ(format_ll("%zo", 8LL), libc_snprintf("%zo", static_cast<std::size_t>(8)));
    CHECK_STR_EQ(format_ll("%zd", 42LL), libc_snprintf("%zd", static_cast<std::size_t>(42)));
    {
        const std::size_t v = static_cast<std::size_t>(-1);
        printf_vector::vector_input in;
        in.add(static_cast<long long>(v));
        CHECK_STR_EQ(printf_vector::format("%zu", &in), libc_snprintf("%zu", v));
    }

    // t: signed uses ptrdiff_t; unsigned uses size_t.
    CHECK_STR_EQ(format_ll("%td", 42LL), libc_snprintf("%td", static_cast<std::ptrdiff_t>(42)));
    CHECK_STR_EQ(format_ll("%td", -42LL), libc_snprintf("%td", static_cast<std::ptrdiff_t>(-42)));
    CHECK_STR_EQ(format_ll("%ti", 42LL), libc_snprintf("%ti", static_cast<std::ptrdiff_t>(42)));
    CHECK_STR_EQ(format_ll("%tx", 0xffLL), libc_snprintf("%tx", static_cast<std::size_t>(0xff)));
    CHECK_STR_EQ(format_ll("%tu", 42LL), libc_snprintf("%tu", static_cast<std::size_t>(42)));

    // Width and precision still apply with a length modifier.
    CHECK_STR_EQ(format_ll("%5ld", 42LL), libc_snprintf("%5ld", 42L));
    CHECK_STR_EQ(format_ll("%.5lld", 42LL), libc_snprintf("%.5lld", 42LL));
    CHECK_STR_EQ(format_ll("%8.5zu", 42LL), libc_snprintf("%8.5zu", static_cast<std::size_t>(42)));

    // Missing argument: keep the literal prefix, do not invent a value.
    {
        printf_vector::vector_input empty;
        CHECK_STR_EQ(printf_vector::format("n=%hhd end", &empty), "n=");
        CHECK_STR_EQ(printf_vector::format("n=%hd end", &empty), "n=");
        CHECK_STR_EQ(printf_vector::format("n=%ld end", &empty), "n=");
        CHECK_STR_EQ(printf_vector::format("n=%lld end", &empty), "n=");
        CHECK_STR_EQ(printf_vector::format("n=%jd end", &empty), "n=");
        CHECK_STR_EQ(printf_vector::format("n=%zu end", &empty), "n=");
        CHECK_STR_EQ(printf_vector::format("n=%td end", &empty), "n=");
        CHECK_STR_EQ(printf_vector::format("n=%I8d end", &empty), "n=");
        CHECK_STR_EQ(printf_vector::format("n=%I16d end", &empty), "n=");
        CHECK_STR_EQ(printf_vector::format("n=%I32d end", &empty), "n=");
        CHECK_STR_EQ(printf_vector::format("n=%I64d end", &empty), "n=");
    }

#if defined(_WIN32)
    // I32 / I64 are real length modifiers on Windows (MSVC / the UCRT).
    CHECK_STR_EQ(format_int("%I32d", 42), "42");
    CHECK_STR_EQ(format_int("%I32d", -42), "-42");
    CHECK_STR_EQ(format_int("%I32i", 42), "42");
    CHECK_STR_EQ(format_int("%I32u", 42), "42");
    CHECK_STR_EQ(format_int("%I32x", 255), "ff");
    CHECK_STR_EQ(format_int("%I32d", INT_MAX), libc_snprintf("%I32d", INT_MAX));
    CHECK_STR_EQ(format_ll("%I64d", 1234567890123LL), "1234567890123");
    CHECK_STR_EQ(format_ll("%I64d", -1234567890123LL), "-1234567890123");
    CHECK_STR_EQ(format_ll("%I64i", 42LL), "42");
    CHECK_STR_EQ(format_ll("%I64u", 42LL), "42");
    CHECK_STR_EQ(format_ll("%I64x", 0xffLL), "ff");
    CHECK_STR_EQ(format_ll("%I64X", 0xffLL), "FF");
    CHECK_STR_EQ(format_ll("%I64d", LLONG_MAX), libc_snprintf("%I64d", LLONG_MAX));
    CHECK_STR_EQ(format_ll("%I64d", LLONG_MIN), libc_snprintf("%I64d", LLONG_MIN));

    // I8 / I16 are parsed and forwarded to the C library as written.
    CHECK_STR_EQ(format_int("%I8d", 42), libc_snprintf("%I8d", 42));
    CHECK_STR_EQ(format_int("%I16d", 42), libc_snprintf("%I16d", 42));
#endif
}

// --- Insufficient arguments ------------------------------------------------
// Library contract (not libc's undefined missing-argument behavior): keep the
// literal prefix, do not fabricate a value (such as 0), and stop at the failed
// specifier. format() returns that prefix; snprintfv/printfv return -1.

void test_insufficient_args() {
    printf_vector::vector_input empty;
    CHECK_STR_EQ(printf_vector::format("%d", &empty), "");
    CHECK_STR_EQ(printf_vector::format("val=%d end", &empty), "val=");
    CHECK_STR_EQ(printf_vector::format("%s", &empty), "");
    CHECK_STR_EQ(printf_vector::format("%f", &empty), "");
    CHECK_STR_EQ(printf_vector::format("w=%*d", &empty), "w=");
    CHECK_STR_EQ(printf_vector::format("%c", &empty), "");
}

// --- Custom input: NULL string ---------------------------------------------

void test_null_string_input() {
    null_string_input in;
    CHECK_STR_EQ(printf_vector::format("%s", &in), "(null)");
}

// --- snprintfv: fit, truncation, NUL, return value -------------------------
// Reasonable expectation matches libc snprintf: if n > 0, write at most n-1
// characters, always NUL-terminate, do not write past the buffer, and return
// the length that would have been written (excluding the NUL). n == 0 writes
// nothing and still returns that length.

void test_snprintfv_fits() {
    printf_vector::vector_input in;
    in.add(42);

    char buf[16];
    std::memset(buf, 'Z', sizeof(buf));
    const int rc = printf_vector::snprintfv(buf, sizeof(buf), "x=%d", &in);
    CHECK_INT_EQ(rc, 4);
    CHECK_STR_EQ(std::string(buf), "x=42");
    CHECK(buf[4] == '\0');
    CHECK(buf[5] == 'Z');
}

void test_snprintfv_matches_format_when_buffer_is_large() {
    printf_vector::vector_input in;
    in.add(42);
    in.add("ok", 2);
    const char *fmt = "n=%d s=%s";
    const std::string want = printf_vector::format(fmt, &in);

    in.reset_index();
    char buf[64];
    const int rc = printf_vector::snprintfv(buf, sizeof(buf), fmt, &in);
    CHECK_INT_EQ(rc, static_cast<long long>(want.size()));
    CHECK_STR_EQ(std::string(buf), want);
}

void test_snprintfv_truncation_and_nul() {
    printf_vector::vector_input empty;
    const char *fmt = "hello"; // 5 chars; libc needs 6 bytes with NUL

    {
        char storage[8];
        std::memset(storage, 'Z', sizeof(storage));
        const int rc = printf_vector::snprintfv(storage, 3, fmt, &empty);
        CHECK_INT_EQ(rc, 5);
        CHECK(storage[0] == 'h');
        CHECK(storage[1] == 'e');
        CHECK(storage[2] == '\0');
        CHECK(storage[3] == 'Z');
    }
    {
        char storage[8];
        std::memset(storage, 'Z', sizeof(storage));
        const int rc = printf_vector::snprintfv(storage, 1, fmt, &empty);
        CHECK_INT_EQ(rc, 5);
        CHECK(storage[0] == '\0');
        CHECK(storage[1] == 'Z');
    }
    {
        char storage[8];
        std::memset(storage, 'Z', sizeof(storage));
        const int rc = printf_vector::snprintfv(storage, 6, fmt, &empty);
        CHECK_INT_EQ(rc, 5);
        CHECK_STR_EQ(std::string(storage), "hello");
        CHECK(storage[5] == '\0');
        CHECK(storage[6] == 'Z');
    }
}

void test_snprintfv_n0() {
    printf_vector::vector_input empty;
    char dummy = 'Z';
    const int rc_dummy = printf_vector::snprintfv(&dummy, 0, "hello", &empty);
    CHECK_INT_EQ(rc_dummy, 5);
    CHECK(dummy == 'Z');

    const int rc_null = printf_vector::snprintfv(static_cast<char *>(0), 0, "hello", &empty);
    CHECK_INT_EQ(rc_null, 5);
}

void test_snprintfv_insufficient_args() {
    printf_vector::vector_input empty;
    char buf[16];
    std::memset(buf, 'Z', sizeof(buf));
    const int rc = printf_vector::snprintfv(buf, sizeof(buf), "val=%d end", &empty);
    CHECK_INT_EQ(rc, -1);
    CHECK_STR_EQ(std::string(buf), "val=");
    CHECK(buf[4] == '\0');
}


// --- Type mismatch (vector_input records stored type) ----------------------
// Wrong stored type follows the missing-argument contract: keep the literal
// prefix, do not invent a value, and stop.

void test_type_mismatch() {
    {
        printf_vector::vector_input in;
        in.add("nope", 4);
        CHECK_STR_EQ(printf_vector::format("%d", &in), "");
        CHECK_STR_EQ(printf_vector::format("x=%d y", &in), "x=");
    }
    {
        printf_vector::vector_input in;
        in.add(42);
        CHECK_STR_EQ(printf_vector::format("%s", &in), "");
        CHECK_STR_EQ(printf_vector::format("s=%s end", &in), "s=");
    }
    {
        printf_vector::vector_input in;
        in.add(3.14);
        CHECK_STR_EQ(printf_vector::format("%d", &in), "");
        CHECK_STR_EQ(printf_vector::format("%s", &in), "");
    }
    {
        printf_vector::vector_input in;
        in.add(static_cast<void *>(0));
        CHECK_STR_EQ(printf_vector::format("%d", &in), "");
        CHECK_STR_EQ(printf_vector::format("%s", &in), "");
    }
    {
        // '*' width requires an integer; a string is a mismatch.
        printf_vector::vector_input in;
        in.add("wide", 4);
        in.add(7);
        CHECK_STR_EQ(printf_vector::format("%*d", &in), "");
        CHECK_STR_EQ(printf_vector::format("w=%*d", &in), "w=");
    }
    {
        printf_vector::vector_input in;
        in.add(1.5);
        in.add(7);
        CHECK_STR_EQ(printf_vector::format("%*d", &in), "");
    }
    {
        char buf[16];
        std::memset(buf, 'Z', sizeof(buf));
        printf_vector::vector_input in;
        in.add("x", 1);
        const int rc = printf_vector::snprintfv(buf, sizeof(buf), "n=%d!", &in);
        CHECK_INT_EQ(rc, -1);
        CHECK_STR_EQ(std::string(buf), "n=");
        CHECK(buf[2] == '\0');
    }
}

// --- Null format / null args -----------------------------------------------

void test_null_format_or_args() {
    printf_vector::vector_input in;
    in.add(1);

    CHECK_STR_EQ(printf_vector::format(static_cast<const char *>(0), &in), "");
    CHECK_STR_EQ(printf_vector::format("%d", static_cast<printf_vector::input_interface *>(0)), "");
    CHECK_STR_EQ(printf_vector::format(static_cast<const char *>(0),
                                       static_cast<printf_vector::input_interface *>(0)),
                 "");

    CHECK_INT_EQ(printf_vector::printfv(static_cast<const char *>(0), &in), -1);
    CHECK_INT_EQ(printf_vector::printfv("%d", static_cast<printf_vector::input_interface *>(0)), -1);

    char buf[8];
    std::memset(buf, 'Z', sizeof(buf));
    const int rc1 = printf_vector::snprintfv(buf, sizeof(buf), static_cast<const char *>(0), &in);
    CHECK_INT_EQ(rc1, -1);
    CHECK(buf[0] == '\0');
    CHECK(buf[1] == 'Z');

    std::memset(buf, 'Z', sizeof(buf));
    const int rc2 = printf_vector::snprintfv(buf, sizeof(buf), "%d",
                                             static_cast<printf_vector::input_interface *>(0));
    CHECK_INT_EQ(rc2, -1);
    CHECK(buf[0] == '\0');
}

// --- Unknown / positional conversions preserve specifier text --------------

void test_unknown_and_positional_specifiers() {
    printf_vector::vector_input empty;
    CHECK_STR_EQ(printf_vector::format("%q", &empty), "%q");
    CHECK_STR_EQ(printf_vector::format("%a", &empty), "%a");
    CHECK_STR_EQ(printf_vector::format("%n", &empty), "%n");
    CHECK_STR_EQ(printf_vector::format("%#08q", &empty), "%#08q");
    CHECK_STR_EQ(printf_vector::format("pre=%q post", &empty), "pre=%q post");
    CHECK_STR_EQ(printf_vector::format("%1$d", &empty), "%1$d");
    CHECK_STR_EQ(printf_vector::format("%2$s", &empty), "%2$s");
    CHECK_STR_EQ(printf_vector::format("%llq", &empty), "%llq");

    // Unknown conversion must not consume a conversion argument.
    printf_vector::vector_input in;
    in.add(42);
    CHECK_STR_EQ(printf_vector::format("%q%d", &in), "%q42");
    in.reset_index();
    CHECK_STR_EQ(printf_vector::format("%1$d%d", &in), "%1$d42");
}

// --- Null %s / %p honor width, precision, and flags ------------------------

void test_null_string_and_pointer_padding() {
    null_string_input null_str;
    CHECK_STR_EQ(printf_vector::format("%s", &null_str), "(null)");
    CHECK_STR_EQ(printf_vector::format("%10s", &null_str), "    (null)");
    CHECK_STR_EQ(printf_vector::format("%-10s", &null_str), "(null)    ");
    CHECK_STR_EQ(printf_vector::format("%.3s", &null_str), "(nu");
    CHECK_STR_EQ(printf_vector::format("%8.3s", &null_str), "     (nu");

    CHECK_STR_EQ(format_ptr("%p", static_cast<void *>(0)), "(nil)");
    CHECK_STR_EQ(format_ptr("%10p", static_cast<void *>(0)), "     (nil)");
    CHECK_STR_EQ(format_ptr("%-10p", static_cast<void *>(0)), "(nil)     ");
    CHECK_STR_EQ(format_ptr("%.3p", static_cast<void *>(0)), "(ni");

    {
        printf_vector::vector_input in;
        in.add(10);
        in.add(static_cast<const char *>(0));
        CHECK_STR_EQ(printf_vector::format("%*s", &in), "    (null)");
    }
    {
        printf_vector::vector_input in;
        in.add(10);
        in.add(static_cast<void *>(0));
        CHECK_STR_EQ(printf_vector::format("%*p", &in), "     (nil)");
    }
}

// --- Expanded vector_input::add overloads ----------------------------------

void test_add_overloads() {
    {
        printf_vector::vector_input in;
        in.add(std::string("std"));
        CHECK_STR_EQ(printf_vector::format("%s", &in), "std");
    }
    {
        printf_vector::vector_input in;
        in.add("c_str");
        CHECK_STR_EQ(printf_vector::format("%s", &in), "c_str");
    }
    {
        printf_vector::vector_input in;
        in.add(static_cast<const char *>(0));
        CHECK_STR_EQ(printf_vector::format("%s", &in), "(null)");
    }
    {
        printf_vector::vector_input in;
        in.add(static_cast<const char *>(0), 0);
        CHECK_STR_EQ(printf_vector::format("%s", &in), "(null)");
    }
    {
        printf_vector::vector_input in;
        in.add("");
        CHECK_STR_EQ(printf_vector::format("%s", &in), "");
    }
    {
        printf_vector::vector_input in;
        in.add(42u);
        CHECK_STR_EQ(printf_vector::format("%u", &in), "42");
        in.reset_index();
        CHECK_STR_EQ(printf_vector::format("%d", &in), "42");
    }
    {
        printf_vector::vector_input in;
        in.add(static_cast<unsigned long>(99));
        CHECK_STR_EQ(printf_vector::format("%lu", &in), libc_snprintf("%lu", 99UL));
    }
    {
        const unsigned long long big = (1ULL << 63) | 1ULL; // > LLONG_MAX bit pattern
        printf_vector::vector_input in;
        in.add(big);
        CHECK_STR_EQ(printf_vector::format("%llu", &in), libc_printf("%llu", big));
        in.reset_index();
        CHECK_STR_EQ(printf_vector::format("%llx", &in), libc_printf("%llx", big));
    }
    {
        const std::size_t n = 123;
        printf_vector::vector_input in;
        in.add(n);
        CHECK_STR_EQ(printf_vector::format("%zu", &in), libc_snprintf("%zu", n));
    }
}

} // namespace

int main() {
    test_empty_format_and_literals();
    test_single_int_formats();
    test_single_long_long_formats();
    test_single_double_formats();
    test_single_char_string_pointer();
    test_width_and_precision();
    test_star_width_and_precision();
    test_flags();
    test_special_strings();
    test_mixed_and_reset();
    test_extra_args_ignored();
    test_readme_example();
    test_percent_and_trailing();
    test_length_modifiers();
    test_insufficient_args();
    test_null_string_input();
    test_snprintfv_fits();
    test_snprintfv_matches_format_when_buffer_is_large();
    test_snprintfv_truncation_and_nul();
    test_snprintfv_n0();
    test_snprintfv_insufficient_args();
    test_type_mismatch();
    test_null_format_or_args();
    test_unknown_and_positional_specifiers();
    test_null_string_and_pointer_padding();
    test_add_overloads();

    std::fprintf(g_failed ? stderr : stdout, "%d passed, %d failed\n", g_passed, g_failed);
    return g_failed == 0 ? 0 : 1;
}
