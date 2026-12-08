#pragma once

#include <climits>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

// Version is manually set in code and bumped when a release is intended.
#define PRINTF_VECTOR_VERSION "1.1.0"

namespace printf_vector {

    class input_interface {
    public:
        virtual ~input_interface() {}

        virtual void reset_index() = 0;

        virtual long long get_int(int &err) = 0;

        virtual double get_double(int &err) = 0;

        virtual const char *get_string(int &err) = 0;

        virtual void *get_pointer(int &err) = 0;
    };

    class vector_input;

    class input_var {
    public:
        friend class vector_input;

        enum value_type {
            TYPE_INT = 0,
            TYPE_DOUBLE,
            TYPE_STRING,
            TYPE_POINTER
        };

        input_var(int i) : type_(TYPE_INT), ll_(i) {}

        input_var(long long ll) : type_(TYPE_INT), ll_(ll) {}

        // Stores the unsigned bit pattern in ll_ so unsigned conversions keep
        // values above LLONG_MAX (two's-complement cast round-trip).
        static input_var from_unsigned(unsigned long long u) {
            input_var v;
            v.type_ = TYPE_INT;
            v.ll_ = static_cast<long long>(u);
            return v;
        }

        input_var(double d) : type_(TYPE_DOUBLE), d_(d) {}

        input_var(const char *s, size_t len) : type_(TYPE_STRING) {
            if (s == 0) {
                null_string_ = true;
            } else {
                s_.assign(s, len);
            }
        }

        static input_var from_c_str(const char *s) {
            if (s == 0) {
                input_var v;
                v.type_ = TYPE_STRING;
                v.null_string_ = true;
                return v;
            }
            return input_var(s, std::strlen(s));
        }

        static input_var from_string(const std::string &s) {
            return input_var(s.data(), s.size());
        }

        input_var(void *p) : type_(TYPE_POINTER), p_(p) {}

    private:
        input_var() {}

        value_type type_ = TYPE_INT;
        long long ll_ = 0;
        double d_ = 0;
        std::string s_;
        bool null_string_ = false;
        void *p_ = 0;
    };

    class vector_input : public input_interface {
    public:
        vector_input() : index_(0) {
        }

        void add(int i) {
            args_.push_back(input_var(i));
        }

        void add(long long ll) {
            args_.push_back(input_var(ll));
        }

        void add(unsigned int u) {
            args_.push_back(input_var::from_unsigned(static_cast<unsigned long long>(u)));
        }

        void add(unsigned long u) {
            args_.push_back(input_var::from_unsigned(static_cast<unsigned long long>(u)));
        }

        void add(unsigned long long u) {
            args_.push_back(input_var::from_unsigned(u));
        }

        void add(double d) {
            args_.push_back(input_var(d));
        }

        void add(const char *s, size_t len) {
            args_.push_back(input_var(s, len));
        }

        // Null pointer stores a null string (for %s -> "(null)"); non-null uses strlen.
        void add(const char *s) {
            args_.push_back(input_var::from_c_str(s));
        }

        void add(const std::string &s) {
            args_.push_back(input_var::from_string(s));
        }

        void add(void *p) {
            args_.push_back(input_var(p));
        }

        virtual void reset_index() override {
            index_ = 0;
        }

        virtual long long get_int(int &err) override {
            if (index_ >= args_.size()) {
                err = -1;
                return 0;
            }
            if (args_[index_].type_ != input_var::TYPE_INT) {
                err = -1;
                return 0;
            }
            return args_[index_++].ll_;
        }

        virtual double get_double(int &err) override {
            if (index_ >= args_.size()) {
                err = -1;
                return 0;
            }
            if (args_[index_].type_ != input_var::TYPE_DOUBLE) {
                err = -1;
                return 0;
            }
            return args_[index_++].d_;
        }

        virtual const char *get_string(int &err) override {
            if (index_ >= args_.size()) {
                err = -1;
                return "";
            }
            if (args_[index_].type_ != input_var::TYPE_STRING) {
                err = -1;
                return "";
            }
            const input_var &v = args_[index_++];
            if (v.null_string_) {
                return 0;
            }
            return v.s_.c_str();
        }

        virtual void *get_pointer(int &err) override {
            if (index_ >= args_.size()) {
                err = -1;
                return 0;
            }
            if (args_[index_].type_ != input_var::TYPE_POINTER) {
                err = -1;
                return 0;
            }
            return args_[index_++].p_;
        }

    private:
        std::vector<input_var> args_;
        size_t index_ = 0;
    };

    class output_interface {
    public:
        virtual ~output_interface() {}

        virtual void write_string(const char *str, size_t len) = 0;

        virtual size_t get_length() = 0;
    };

#define ADVANCE_IN_FORMAT_STRING(cptr_) do { (cptr_)++; if (!*(cptr_)) return -1; } while(0)

#define CHECK_ERR_IN_FORMAT_STRING(err) do { if (err) return err; } while(0)

    typedef unsigned int printf_flags_t;

// internal flag definitions
    static const int FLAGS_SIGNED = (1U << 14U);

    enum length_mod {
        LEN_DEFAULT = 0,
        LEN_HH,
        LEN_H,
        LEN_L,
        LEN_LL,
        LEN_J,
        LEN_Z,
        LEN_T,
        LEN_I8,
        LEN_I16,
        LEN_I32,
        LEN_I64
    };

    static inline int clamp_to_int(long long v) {
        if (v > static_cast<long long>(INT_MAX)) {
            return INT_MAX;
        }
        if (v < static_cast<long long>(INT_MIN)) {
            return INT_MIN;
        }
        return static_cast<int>(v);
    }

    static inline long clamp_to_long(long long v) {
        if (v > static_cast<long long>(LONG_MAX)) {
            return LONG_MAX;
        }
        if (v < static_cast<long long>(LONG_MIN)) {
            return LONG_MIN;
        }
        return static_cast<long>(v);
    }

    // internal test if char is a digit (0-9)
    static inline bool is_digit_(char ch) {
        return (ch >= '0') && (ch <= '9');
    }

    // internal ASCII string to unsigned conversion
    static unsigned int atou_(const char **str) {
        unsigned int i = 0U;
        while (is_digit_(**str)) {
            i = i * 10U + (unsigned int) (*((*str)++) - '0');
        }
        return i;
    }

    template<typename T>
    static inline void
    format_string(output_interface *output, const char *fmt, bool has_width_input, bool has_precision_input,
                  long long width_input, long long precision_input, T t) {
        // '*' width/precision in snprintf expect int, not long long.
        const int width = clamp_to_int(width_input);
        const int precision = clamp_to_int(precision_input);

        int sz = 0;
        if (has_width_input && has_precision_input) {
            sz = std::snprintf(nullptr, 0, fmt, width, precision, t);
        } else if (has_precision_input) {
            sz = std::snprintf(nullptr, 0, fmt, precision, t);
        } else if (has_width_input) {
            sz = std::snprintf(nullptr, 0, fmt, width, t);
        } else {
            sz = std::snprintf(nullptr, 0, fmt, t);
        }
        if (sz < 0) {
            return;
        }

        std::vector<char> buf(static_cast<size_t>(sz) + 1U);
        if (has_width_input && has_precision_input) {
            std::snprintf(&buf[0], buf.size(), fmt, width, precision, t);
        } else if (has_precision_input) {
            std::snprintf(&buf[0], buf.size(), fmt, precision, t);
        } else if (has_width_input) {
            std::snprintf(&buf[0], buf.size(), fmt, width, t);
        } else {
            std::snprintf(&buf[0], buf.size(), fmt, t);
        }
        output->write_string(&buf[0], static_cast<size_t>(sz));
    }

    static inline void
    format_signed_arg(output_interface *output, const char *fmt, bool has_width_input, bool has_precision_input,
                      long long width_input, long long precision_input, long long value, length_mod len) {
        switch (len) {
            case LEN_L:
                format_string(output, fmt, has_width_input, has_precision_input, width_input, precision_input,
                              clamp_to_long(value));
                break;
            case LEN_LL:
            case LEN_J:
            case LEN_I64:
                format_string(output, fmt, has_width_input, has_precision_input, width_input, precision_input, value);
                break;
            case LEN_Z:
                format_string(output, fmt, has_width_input, has_precision_input, width_input, precision_input,
                              static_cast<size_t>(value));
                break;
            case LEN_T:
                format_string(output, fmt, has_width_input, has_precision_input, width_input, precision_input,
                              static_cast<std::ptrdiff_t>(value));
                break;
            default:
                // %d / %hd / %hhd / %I32d and friends: variadic default promotion is int.
                format_string(output, fmt, has_width_input, has_precision_input, width_input, precision_input,
                              clamp_to_int(value));
                break;
        }
    }

    static inline void
    format_unsigned_arg(output_interface *output, const char *fmt, bool has_width_input, bool has_precision_input,
                        long long width_input, long long precision_input, long long value, length_mod len) {
        const unsigned long long u = static_cast<unsigned long long>(value);
        switch (len) {
            case LEN_L:
                format_string(output, fmt, has_width_input, has_precision_input, width_input, precision_input,
                              static_cast<unsigned long>(u));
                break;
            case LEN_LL:
            case LEN_J:
            case LEN_I64:
                format_string(output, fmt, has_width_input, has_precision_input, width_input, precision_input, u);
                break;
            case LEN_Z:
            case LEN_T:
                format_string(output, fmt, has_width_input, has_precision_input, width_input, precision_input,
                              static_cast<size_t>(u));
                break;
            default:
                format_string(output, fmt, has_width_input, has_precision_input, width_input, precision_input,
                              static_cast<unsigned int>(u));
                break;
        }
    }

    // Format a fixed token (e.g. "(null)" / "(nil)") with the original specifier's
    // flags, width, and precision, as if it were a %s conversion. Length modifiers
    // are dropped so %lp / %ls side effects cannot appear.
    static inline void
    format_token_as_string(output_interface *output, const char *spec_start, const char *conv,
                           bool has_width_input, bool has_precision_input,
                           long long width_input, long long precision_input, const char *token) {
        std::vector<char> fmt;
        fmt.reserve(static_cast<size_t>(conv - spec_start) + 2U);
        fmt.push_back('%');
        const char *p = spec_start + 1;
        while (p < conv && (*p == '-' || *p == '+' || *p == ' ' || *p == '#' || *p == '0')) {
            fmt.push_back(*p++);
        }
        if (p < conv && is_digit_(*p)) {
            while (p < conv && is_digit_(*p)) {
                fmt.push_back(*p++);
            }
        } else if (p < conv && *p == '*') {
            fmt.push_back(*p++);
        }
        if (p < conv && *p == '.') {
            fmt.push_back(*p++);
            if (p < conv && is_digit_(*p)) {
                while (p < conv && is_digit_(*p)) {
                    fmt.push_back(*p++);
                }
            } else if (p < conv && *p == '*') {
                fmt.push_back(*p++);
            }
        }
        // Skip any length modifiers; force %s.
        fmt.push_back('s');
        fmt.push_back('\0');
        format_string(output, fmt.data(), has_width_input, has_precision_input, width_input, precision_input, token);
    }

    static inline int format_string_loop(output_interface *output, const char *format, input_interface *args) {
        if (format == 0 || args == 0) {
            return -1;
        }

        int err = 0;

        std::vector<char> tmp_format_buffer(std::strlen(format) + 1);
        const char *tmp_format_start = 0;

        while (*format) {
            if (*format != '%') {
                // Write a maximal literal run in one call.
                const char *literal_start = format;
                do {
                    format++;
                } while (*format && *format != '%');
                output->write_string(literal_start, static_cast<size_t>(format - literal_start));
                continue;
            }

            tmp_format_start = format;

            // We're parsing a format specifier: %[flags][width][.precision][length]
            ADVANCE_IN_FORMAT_STRING(format);

            printf_flags_t flags = 0;

            // evaluate flags field: - + space # 0
            while (*format == '-' || *format == '+' || *format == ' ' || *format == '#' || *format == '0') {
                ADVANCE_IN_FORMAT_STRING(format);
            }

            bool has_width_input = false;
            long long width_input = 0;

            // evaluate width field
            if (is_digit_(*format)) {
                atou_(&format);
                if (!*format) {
                    return -1;
                }
            } else if (*format == '*') {
                has_width_input = true;
                width_input = args->get_int(err);
                CHECK_ERR_IN_FORMAT_STRING(err);
                ADVANCE_IN_FORMAT_STRING(format);
            }

            bool has_precision_input = false;
            long long precision_input = 0;

            // evaluate precision field
            if (*format == '.') {
                ADVANCE_IN_FORMAT_STRING(format);
                if (is_digit_(*format)) {
                    atou_(&format);
                    if (!*format) {
                        return -1;
                    }
                } else if (*format == '*') {
                    has_precision_input = true;
                    precision_input = args->get_int(err);
                    CHECK_ERR_IN_FORMAT_STRING(err);
                    ADVANCE_IN_FORMAT_STRING(format);
                }
            }

            // evaluate length field
            length_mod len = LEN_DEFAULT;
            switch (*format) {
                case 'I' : {
                    ADVANCE_IN_FORMAT_STRING(format);
                    // Greedily parse for size in bits: 8, 16, 32 or 64
                    switch (*format) {
                        case '8':
                            len = LEN_I8;
                            ADVANCE_IN_FORMAT_STRING(format);
                            break;
                        case '1':
                            ADVANCE_IN_FORMAT_STRING(format);
                            if (*format == '6') {
                                len = LEN_I16;
                                ADVANCE_IN_FORMAT_STRING(format);
                            }
                            break;
                        case '3':
                            ADVANCE_IN_FORMAT_STRING(format);
                            if (*format == '2') {
                                len = LEN_I32;
                                ADVANCE_IN_FORMAT_STRING(format);
                            }
                            break;
                        case '6':
                            ADVANCE_IN_FORMAT_STRING(format);
                            if (*format == '4') {
                                len = LEN_I64;
                                ADVANCE_IN_FORMAT_STRING(format);
                            }
                            break;
                        default:
                            break;
                    }
                    break;
                }
                case 'l' :
                    ADVANCE_IN_FORMAT_STRING(format);
                    if (*format == 'l') {
                        len = LEN_LL;
                        ADVANCE_IN_FORMAT_STRING(format);
                    } else {
                        len = LEN_L;
                    }
                    break;
                case 'h' :
                    ADVANCE_IN_FORMAT_STRING(format);
                    if (*format == 'h') {
                        len = LEN_HH;
                        ADVANCE_IN_FORMAT_STRING(format);
                    } else {
                        len = LEN_H;
                    }
                    break;
                case 't' :
                    len = LEN_T;
                    ADVANCE_IN_FORMAT_STRING(format);
                    break;
                case 'j' :
                    len = LEN_J;
                    ADVANCE_IN_FORMAT_STRING(format);
                    break;
                case 'z' :
                    len = LEN_Z;
                    ADVANCE_IN_FORMAT_STRING(format);
                    break;
                default:
                    break;
            }

            // evaluate specifier
            switch (*format) {
                case 'd' :
                case 'i' :
                case 'u' :
                case 'x' :
                case 'X' :
                case 'o' :
                case 'b' : {
                    if (*format == 'd' || *format == 'i') {
                        flags |= FLAGS_SIGNED;
                    }

                    format++;

                    // Read the argument first so a missing/mismatched value is not formatted as 0.
                    const long long value = args->get_int(err);
                    CHECK_ERR_IN_FORMAT_STRING(err);

                    std::memcpy(tmp_format_buffer.data(), tmp_format_start,
                                static_cast<size_t>(format - tmp_format_start));
                    tmp_format_buffer[static_cast<size_t>(format - tmp_format_start)] = '\0';

                    if (flags & FLAGS_SIGNED) {
                        format_signed_arg(output, tmp_format_buffer.data(), has_width_input, has_precision_input,
                                          width_input, precision_input, value, len);
                    } else {
                        format_unsigned_arg(output, tmp_format_buffer.data(), has_width_input, has_precision_input,
                                            width_input, precision_input, value, len);
                    }
                    break;
                }
                case 'f' :
                case 'F' :
                case 'e':
                case 'E':
                case 'g':
                case 'G': {
                    const double value = args->get_double(err);
                    CHECK_ERR_IN_FORMAT_STRING(err);

                    std::memcpy(tmp_format_buffer.data(), tmp_format_start,
                                static_cast<size_t>(format - tmp_format_start + 1));
                    tmp_format_buffer[static_cast<size_t>(format - tmp_format_start + 1)] = '\0';

                    format_string(output, tmp_format_buffer.data(), has_width_input, has_precision_input,
                                  width_input, precision_input, value);

                    format++;
                    break;
                }
                case 'c' : {
                    const long long value = args->get_int(err);
                    CHECK_ERR_IN_FORMAT_STRING(err);

                    std::memcpy(tmp_format_buffer.data(), tmp_format_start,
                                static_cast<size_t>(format - tmp_format_start + 1));
                    tmp_format_buffer[static_cast<size_t>(format - tmp_format_start + 1)] = '\0';

                    format_string(output, tmp_format_buffer.data(), has_width_input, has_precision_input,
                                  width_input, precision_input, clamp_to_int(value));

                    format++;
                    break;
                }

                case 's' : {
                    const char *p = args->get_string(err);
                    CHECK_ERR_IN_FORMAT_STRING(err);
                    if (p == 0) {
                        format_token_as_string(output, tmp_format_start, format, has_width_input,
                                               has_precision_input, width_input, precision_input, "(null)");
                    } else {
                        std::memcpy(tmp_format_buffer.data(), tmp_format_start,
                                    static_cast<size_t>(format - tmp_format_start + 1));
                        tmp_format_buffer[static_cast<size_t>(format - tmp_format_start + 1)] = '\0';

                        format_string(output, tmp_format_buffer.data(), has_width_input, has_precision_input,
                                      width_input, precision_input, p);
                    }
                    format++;
                    break;
                }

                case 'p' : {
                    void *value = args->get_pointer(err);
                    CHECK_ERR_IN_FORMAT_STRING(err);
                    if (value == 0) {
                        // Keep the glibc-style "(nil)" token; apply width/precision/flags
                        // via %s so the unadorned result stays "(nil)" on every platform.
                        format_token_as_string(output, tmp_format_start, format, has_width_input,
                                               has_precision_input, width_input, precision_input, "(nil)");
                    } else {
                        std::memcpy(tmp_format_buffer.data(), tmp_format_start,
                                    static_cast<size_t>(format - tmp_format_start + 1));
                        tmp_format_buffer[static_cast<size_t>(format - tmp_format_start + 1)] = '\0';

                        format_string(output, tmp_format_buffer.data(), has_width_input, has_precision_input,
                                      width_input, precision_input, value);
                    }
                    format++;
                    break;
                }

                case '%' :
                    output->write_string("%", 1);
                    format++;
                    break;

                default :
                    // Unknown conversion (including positional forms like %1$d):
                    // preserve the original specifier text and do not consume a
                    // conversion argument.
                    output->write_string(tmp_format_start,
                                         static_cast<size_t>(format - tmp_format_start + 1));
                    format++;
                    break;
            }
        }

        return 0;
    }

    class stdout_output : public output_interface {
    public:
        virtual void write_string(const char *s, size_t n) override {
            printf("%.*s", (int) n, s);
            _length += n;
        }

        virtual size_t get_length() override { return _length; }

    private:
        size_t _length = 0;
    };

    static inline int printfv(const char *fmt, input_interface *args) {
        if (fmt == 0 || args == 0) {
            return -1;
        }
        stdout_output output;
        const int err = format_string_loop(&output, fmt, args);
        if (err) {
            return err;
        }
        return (int) output.get_length();
    }

    // Writes at most n-1 characters when n > 0, always NUL-terminates, and
    // reports the untruncated length via get_length() (libc snprintf contract).
    class buffer_output : public output_interface {
    public:
        buffer_output(char *buffer, size_t size) : _buffer(buffer), _size(size) {}

        virtual void write_string(const char *s, size_t n) override {
            _total += n;
            if (_size == 0 || _buffer == 0) {
                return;
            }
            const size_t cap = _size - 1;
            if (_written >= cap) {
                return;
            }
            if (n > cap - _written) {
                n = cap - _written;
            }
            std::memcpy(_buffer + _written, s, n);
            _written += n;
        }

        virtual size_t get_length() override { return _total; }

        void write_terminator() {
            if (_size == 0 || _buffer == 0) {
                return;
            }
            _buffer[_written] = '\0';
        }

    private:
        char *_buffer;
        size_t _size;
        size_t _written = 0;
        size_t _total = 0;
    };

    static inline int snprintfv(char *s, size_t n, const char *format, input_interface *args) {
        buffer_output output(s, n);
        if (format == 0 || args == 0) {
            output.write_terminator();
            return -1;
        }
        const int err = format_string_loop(&output, format, args);
        output.write_terminator();
        if (err) {
            return err;
        }
        return (int) output.get_length();
    }

    class string_output : public output_interface {
    public:
        string_output(std::string &str) : _str(str) {}

        virtual void write_string(const char *s, size_t n) override {
            _str.append(s, n);
        }

        virtual size_t get_length() override { return _str.length(); }

    private:
        std::string &_str;
    };

    static inline std::string format(const char *format, input_interface *args) {
        std::string str;
        if (format == 0 || args == 0) {
            return str;
        }
        string_output output(str);
        format_string_loop(&output, format, args);
        return str;
    }

}
