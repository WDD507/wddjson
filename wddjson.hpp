#ifndef WDDJSON_HPP
#define WDDJSON_HPP //"wddjson.hpp"

#include <cstdio>
#include <cstdlib>
#include <cctype>
#include <climits>
#include <cerrno>
#include <iostream>
#include <istream>
#include <ostream>
#include <sstream>
#include <iomanip>
//#include <ios>
#include <string>
#include <vector>
#include <map>
#include <utility>
#include <variant>
//#include <algorithm>
#include <type_traits>
#include <cstdint>
#include <cstddef>
#include <exception>
#include <stdexcept>

namespace WDDWXY {
    class basic_json {
    public:
        // 类型别名定义
        using null_t     = std::nullptr_t;
        // TRAE
        using string_t   = std::string;
        using object_t   = std::map<string_t, basic_json>;
        using array_t    = std::vector<basic_json>;
        using boolean_t      = bool;
        using number_integer32_t  = std::int32_t;
        using number_unsigned32_t = std::uint32_t;
        using number_integer64_t  = std::int64_t;
        using number_unsigned64_t = std::uint64_t;
        using number_float_t      = double;
        // ----

        // TRAE：解析错误专用异常（继承 std::exception），附带出错字节位置
        class parse_error : public std::exception {
        public:
            const size_t byte;                     // 出错位置（字节偏移）
            explicit parse_error(size_t b, const string_t &msg)
                : byte(b), message(msg) {}
            const char *what() const noexcept override {
                return message.c_str();
            }
        private:
            string_t message;
        };

        /*union m_data_t {
            null_t null_pointer;
            object_t object;
            array_t array;
            string_t str;
            boolean_t bln;
            number_integer_t numi64;
            number_unsigned_t numui64;
            number_float_t numf64;
        };*/
        using m_data_t = std::variant<null_t, boolean_t, number_integer64_t,
                                      number_unsigned64_t, number_float_t,
                                      string_t, array_t, object_t>;

        // 类型判断枚举
        enum class value_t : int {
            null = 0,
            boolean = 1,
            number_integer = 2,
            number_unsigned = 3,
            number_float = 4,
            string = 5,
            array = 6,
            object_t = 7
        };
        static_assert(std::variant_size_v<m_data_t> == 8, "");
    private:
        // TRAE ：算术类型且排除 bool（bool 是算术类型！）
        template<typename T>
        using is_number_t = std::integral_constant<bool,
            std::is_arithmetic<T>::value && !std::is_same<T, bool>::value
        >;
        //std::variant<std::nullptr_t> m_data;
        //string_t key;
        m_data_t m_data;

        static boolean_t in_string(const string_t &st, const char &finds) {
            return st.find(finds) != string_t::npos;
        }

        struct parser {
            const string_t &src;
            size_t pos;
        private:
            string_t substr(size_t length=string_t::npos, bool go=false) {
                if (go && (length != string_t::npos)) {
                    this->pos += length;
                }
                return this->src.substr(
                    (go ? (this->pos - length) : this->pos),
                    length
                );
            }
            // TRAE：数字判断（不用 std::isdigit，避开 char 为负和 locale 的坑）
            static bool is_digit(const char c) {
                return c >= '0' && c <= '9';
            }
        public:
            /*parser(const string_t &st="") {
                src = st;
            }*/
            //parser() = default;
            // TRAE：旧实现保留（已废弃，勿删）
#if 0
            size_t skip_whitespace() {
                while ((this->src[this->pos] == ' ')) {
                    this->pos++;
                }
                return this->pos;
            }
            null_t parse_null() {
                if (this->substr(4, false) == "null") {
                    this->pos += 4;
                }
                return nullptr;
                //((this->src.substr(pos, 4) == "null") ? nullptr : 0)
            }
            boolean_t parse_bool() {
                boolean_t result=(this->substr(4, true) == "true");
                if (!(result)) {
                    this->pos += 1;
                }
                return result;
            }
#endif
            // TRAE：JSON 合法空白只有 4 种：空格、\t、\n、\r
            size_t skip_whitespace() {
                while (this->pos < this->src.size()) {
                    const char c = this->src[this->pos];
                    if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
                        ++this->pos;
                    } else {
                        break;
                    }
                }
                return this->pos;
            }
            // TRAE：验证字面量，拼写不对立刻报错（不再静默放过）
            null_t parse_null() {
                if (this->substr(4, false) != "null") {
                    this->throw_error("expected 'null'");
                }
                this->pos += 4;
                return nullptr;
            }
            boolean_t parse_bool() {
                if (this->substr(4, false) == "true") {
                    this->pos += 4;
                    return true;
                }
                if (this->substr(5, false) == "false") {
                    this->pos += 5;
                    return false;
                }
                this->throw_error("expected 'true' or 'false'");
            }
            // TRAE：旧实现保留（已废弃，勿删）
#if 0
            string_t parse_string() {
                string_t result="";
                //std::replace(result.begin(), result.end(), "\\n", "\n");
                size_t end_=0;
                for (size_t i=(++(this->pos));i<this->src.length();i++) {
                    if (src[i] == '\"') {
                        end_ = i + 1;
                        break;
                    }
                }
                const string_t &sub=this->substr(end_ - pos, true);
                bool back_slash=false;
                for (const unsigned char &c : sub) {
                    if (back_slash) {
                        switch (c) {
                            case '\"':
                                result += "\"";
                                break;
                            case '\\':
                                result += "\\";
                                break;
                            case '/':
                                result += "/";
                                break;
                            case 'n':
                                result += "\n";
                                break;
                            case 't':
                                result += "\t";
                                break;
                            case 'r':
                                result += "\r";
                                break;
                            case 'b':
                                result += "\b";
                                break;
                            case 'f':
                                result += "\f";
                                break;
                            case 'u':
                                // TODO: \uXXXX
                                break;
                            default:
                                throw_error("backslash");
                                break;
                        }
                        back_slash = false;
                        continue;
                    }
                    if (c == '\\') {
                        back_slash = true;
                        continue;
                    }else{
                        result += c;
                    }
                }
                return result;
            }
#endif
            // TRAE：正确实现——剥开闭引号、逐字节推进、处理转义与 \uXXXX
            string_t parse_string() {
                if (this->pos >= this->src.size() || this->src[this->pos] != '\"') {
                    this->throw_error("expected '\"'");
                }
                ++this->pos;                      // 跳过开引号
                string_t result;
                while (true) {
                    if (this->pos >= this->src.size()) {
                        this->throw_error("unterminated string");
                    }
                    const unsigned char c = static_cast<unsigned char>(this->src[this->pos]);
                    if (c == '\"') {              // 闭合引号，收工
                        ++this->pos;
                        return result;
                    }
                    if (c == '\\') {              // 转义序列
                        ++this->pos;
                        if (this->pos >= this->src.size()) {
                            this->throw_error("unterminated escape");
                        }
                        const unsigned char e = static_cast<unsigned char>(this->src[this->pos]);
                        switch (e) {
                            case '\"': result += '\"'; ++this->pos; break;
                            case '\\': result += '\\'; ++this->pos; break;
                            case '/':  result += '/';  ++this->pos; break;
                            case 'b':  result += '\b'; ++this->pos; break;
                            case 'f':  result += '\f'; ++this->pos; break;
                            case 'n':  result += '\n'; ++this->pos; break;
                            case 'r':  result += '\r'; ++this->pos; break;
                            case 't':  result += '\t'; ++this->pos; break;
                            case 'u': {
                                ++this->pos;      // 跳过 'u'
                                std::uint32_t cp = this->parse_hex4();
                                if (cp >= 0xD800 && cp <= 0xDBFF) {
                                    // 高代理：后面必须紧跟 \uDC00~\uDFFF
                                    if (this->pos + 1 < this->src.size() &&
                                        this->src[this->pos] == '\\' &&
                                        this->src[this->pos + 1] == 'u') {
                                        this->pos += 2;
                                        const std::uint32_t low = this->parse_hex4();
                                        if (!(low >= 0xDC00 && low <= 0xDFFF)) {
                                            this->throw_error("invalid low surrogate");
                                        }
                                        cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
                                    } else {
                                        this->throw_error("unpaired high surrogate");
                                    }
                                } else if (cp >= 0xDC00 && cp <= 0xDFFF) {
                                    this->throw_error("unpaired low surrogate");
                                }
                                this->append_utf8(result, cp);
                                break;
                            }
                            default:
                                this->throw_error("invalid escape");
                        }
                        continue;
                    }
                    result += static_cast<char>(c);   // 普通字符（UTF-8 多字节逐字节复制）
                    ++this->pos;
                }
            }
            /*number_integer64_t parse_num64();
            number_float_t parse_numfloat();*/
            // TRAE：旧实现保留（已废弃，勿删）
#if 0
            basic_json parse_number() {
                basic_json result=null;
                size_t start=this->pos,end_=this->src.length();
                string_t token="";
                for (size_t i=this->pos;i<this->src.length();i++) {
                    if (!(std::isdigit(src[i])) && (!(
                        (src[i] == '.') ||
                        (src[i] == 'e') ||
                        (src[i] == 'E')
                    ))) {
                        end_ = i;
                        break;
                    }
                }
                errno = 0;
                for (;this->pos<end_;this->pos++) {
                    token = this->src.substr(
                        start, this->pos - start + 1
                    );
                    if (!(
                        (in_string(token, '-')) ||
                        (in_string(token, '.')) ||
                        (in_string(token, 'e')) ||
                        (in_string(token, 'E'))
                    )) {
                        number_unsigned64_t result2=strtoull(
                            token.c_str(),
                            nullptr, 10
                        );
                        if((token[0] == '-') || (result2 <= LLONG_MAX)){
                            /*result = basic_json(
                                strtoll(
                                    token.c_str(),
                                    nullptr, 10)
                            );*/
                            result = basic_json((number_integer64_t)result2);
                        }else{
                            result = basic_json(result2);
                        }
                    }
                    if (
                        (
                            (in_string(token, '-')) ||
                            (in_string(token, '.')) ||
                            (in_string(token, 'e')) ||
                            (in_string(token, 'E'))
                        ) ||
                        (errno == ERANGE)
                    ) {
                        result = basic_json(
                            strtod(token.c_str(), nullptr)
                        );
                    }
                }
                return result;
            }
#endif
            // TRAE：状态机扫描——符号 → 整数 → 小数 → 指数，扫完只转换一次
            basic_json parse_number() {
                const size_t start = this->pos;
                const size_t n = this->src.size();
                size_t i = this->pos;

                if (i < n && this->src[i] == '-') {          // 可选负号
                    ++i;
                }
                if (i >= n) {
                    this->throw_error("invalid number");
                }
                if (this->src[i] == '0') {                   // 整数部分
                    ++i;
                    if (i < n && this->is_digit(this->src[i])) {
                        this->throw_error("leading zeros are not allowed");
                    }
                } else if (this->src[i] >= '1' && this->src[i] <= '9') {
                    while (i < n && this->is_digit(this->src[i])) {
                        ++i;
                    }
                } else {
                    this->throw_error("invalid number");
                }

                bool is_float = false;
                if (i < n && this->src[i] == '.') {          // 小数部分
                    is_float = true;
                    ++i;
                    if (i >= n || !this->is_digit(this->src[i])) {
                        this->throw_error("invalid fraction part");
                    }
                    while (i < n && this->is_digit(this->src[i])) {
                        ++i;
                    }
                }
                if (i < n && (this->src[i] == 'e' || this->src[i] == 'E')) {
                    is_float = true;                         // 指数部分
                    ++i;
                    if (i < n && (this->src[i] == '+' || this->src[i] == '-')) {
                        ++i;
                    }
                    if (i >= n || !this->is_digit(this->src[i])) {
                        this->throw_error("invalid exponent part");
                    }
                    while (i < n && this->is_digit(this->src[i])) {
                        ++i;
                    }
                }

                const string_t token = this->src.substr(start, i - start);
                this->pos = i;                               // 合同：pos 停在数字之后

                if (is_float) {
                    return basic_json(std::strtod(token.c_str(), nullptr));
                }
                errno = 0;
                if (token[0] == '-') {                       // 负数 → int64，溢出降级 double
                    const long long v = std::strtoll(token.c_str(), nullptr, 10);
                    if (errno == ERANGE) {
                        return basic_json(std::strtod(token.c_str(), nullptr));
                    }
                    return basic_json(static_cast<number_integer64_t>(v));
                }
                // 正数：优先 int64（避免"正数存成无符号导致取反出错"）
                const long long v = std::strtoll(token.c_str(), nullptr, 10);
                if (errno != ERANGE) {
                    return basic_json(static_cast<number_integer64_t>(v));
                }
                errno = 0;                                   // 超出 int64 → 再试 uint64
                const unsigned long long uv = std::strtoull(token.c_str(), nullptr, 10);
                if (errno == ERANGE) {
                    return basic_json(std::strtod(token.c_str(), nullptr));
                }
                return basic_json(static_cast<number_unsigned64_t>(uv));
            }
            // TRAE：旧实现保留（已废弃，勿删）
#if 0
            array_t parse_array() {
                array_t result={};
                //
                return result;
            }
            object_t parse_object() {
                object_t result={};
                //
                return result;
            }
#endif
            // TRAE：'[' 值 (',' 值)* ']'，空数组特判
            array_t parse_array() {
                array_t result;
                ++this->pos;                                  // 跳过 '['
                this->skip_whitespace();
                if (this->pos < this->src.size() && this->src[this->pos] == ']') {
                    ++this->pos;                              // 空数组
                    return result;
                }
                while (true) {
                    result.push_back(this->parse_value());    // 元素
                    this->skip_whitespace();
                    if (this->pos >= this->src.size()) {
                        this->throw_error("unterminated array");
                    }
                    const char c = this->src[this->pos];
                    if (c == ',') {
                        ++this->pos;
                        this->skip_whitespace();
                        continue;
                    }
                    if (c == ']') {
                        ++this->pos;
                        return result;
                    }
                    this->throw_error("expected ',' or ']'");
                }
            }
            // TRAE：'{' 键 ':' 值 (',' 键 ':' 值)* '}'，空对象特判
            object_t parse_object() {
                object_t result;
                ++this->pos;                                  // 跳过 '{'
                this->skip_whitespace();
                if (this->pos < this->src.size() && this->src[this->pos] == '}') {
                    ++this->pos;                              // 空对象
                    return result;
                }
                while (true) {
                    this->skip_whitespace();
                    if (this->pos >= this->src.size() || this->src[this->pos] != '\"') {
                        this->throw_error("expected string key");
                    }
                    const string_t key = this->parse_string();
                    this->skip_whitespace();
                    if (this->pos >= this->src.size() || this->src[this->pos] != ':') {
                        this->throw_error("expected ':'");
                    }
                    ++this->pos;
                    result[key] = this->parse_value();        // 值（parse_value 内部会跳空白）
                    this->skip_whitespace();
                    if (this->pos >= this->src.size()) {
                        this->throw_error("unterminated object");
                    }
                    const char c = this->src[this->pos];
                    if (c == ',') {
                        ++this->pos;
                        continue;
                    }
                    if (c == '}') {
                        ++this->pos;
                        return result;
                    }
                    this->throw_error("expected ',' or '}'");
                }
            }
            // TRAE：旧实现保留（已废弃，勿删）
#if 0
            basic_json parse_value() {
                switch (src[this->pos]) {
                    case 'n':
                        return this->parse_null();
                    case 't':
                    case 'f':
                        return this->parse_bool();
                    case '\"':
                        return this->parse_string();
                    case '[':
                        return this->parse_array();
                    case '{':
                        return this->parse_object();
                    default:
                        if (
                            (std::isdigit(src[this->pos])) ||
                            (src[this->pos] == '-')
                        ) {
                            return this->parse_number();
                        }else{
                            this->throw_error("Unexpected character");
                            break;
                        }
                }
                return null;
            }
#endif
            // TRAE：分发器——先跳空白、查边界，再看首字节派活
            basic_json parse_value() {
                this->skip_whitespace();
                if (this->pos >= this->src.size()) {
                    this->throw_error("unexpected end of input");
                }
                switch (this->src[this->pos]) {
                    case 'n':
                        return this->parse_null();
                    case 't':
                    case 'f':
                        return this->parse_bool();
                    case '\"':
                        return this->parse_string();
                    case '[':
                        return this->parse_array();
                    case '{':
                        return this->parse_object();
                    default:
                        if (
                            this->is_digit(this->src[this->pos]) ||
                            this->src[this->pos] == '-'
                        ) {
                            return this->parse_number();
                        }
                        this->throw_error("unexpected character");
                }
                return null;   // 不可达，仅为满足编译器
            }
            // TRAE：旧实现保留（已废弃，勿删）
#if 0
            [[noreturn]] void throw_error(const string_t &msg) {
                throw std::runtime_error("parse error at byte " 
                    + std::to_string(pos) + ": " + msg 
                    + ", near '" + this->substr(10, false) + "...'");
            }
#endif
            // TRAE：改用专用 parse_error，调用方可精确捕获并读取 byte
            [[noreturn]] void throw_error(const string_t &msg) {
                throw parse_error(
                    this->pos,
                    "parse error at byte " + std::to_string(pos) + ": " + msg
                    + ", near '" + this->substr(10, false) + "...'"
                );
            }
            // TRAE：读 4 位十六进制，返回码点
            std::uint32_t parse_hex4() {
                if (this->pos + 4 > this->src.size()) {
                    this->throw_error("truncated \\u escape");
                }
                std::uint32_t value = 0;
                for (int k = 0; k < 4; ++k) {
                    const char h = this->src[this->pos + k];
                    std::uint32_t digit = 0;
                    if (h >= '0' && h <= '9') {
                        digit = static_cast<std::uint32_t>(h - '0');
                    } else if (h >= 'a' && h <= 'f') {
                        digit = static_cast<std::uint32_t>(h - 'a' + 10);
                    } else if (h >= 'A' && h <= 'F') {
                        digit = static_cast<std::uint32_t>(h - 'A' + 10);
                    } else {
                        this->throw_error("invalid hex digit in \\u escape");
                    }
                    value = (value << 4) | digit;
                }
                this->pos += 4;
                return value;
            }
            // TRAE：码点 → UTF-8 字节序列（1~4 字节）
            static void append_utf8(string_t &out, const std::uint32_t cp) {
                if (cp <= 0x7F) {
                    out += static_cast<char>(cp);
                } else if (cp <= 0x7FF) {
                    out += static_cast<char>(0xC0 | (cp >> 6));
                    out += static_cast<char>(0x80 | (cp & 0x3F));
                } else if (cp <= 0xFFFF) {
                    out += static_cast<char>(0xE0 | (cp >> 12));
                    out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
                    out += static_cast<char>(0x80 | (cp & 0x3F));
                } else {
                    out += static_cast<char>(0xF0 | (cp >> 18));
                    out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
                    out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
                    out += static_cast<char>(0x80 | (cp & 0x3F));
                }
            }
        };
    public:
        static int deflt_indent,max_floats;
        static const basic_json null;
        static string_t escape_string(const string_t &s) { // 转义
            string_t result="";
            char unicode_esc[8]="\\u00XX";
            //result += "\"";
            for (const unsigned char &c : s) {
                switch (c) {
                    case '\"':
                        result += "\\\"";
                        break;
                    case '\\':
                        result += "\\\\";
                        break;
                    case '\b':
                        result += "\\b";
                        break;
                    case '\f':
                        result += "\\f";
                        break;
                    case '\n':
                        result += "\\n";
                        break;
                    case '\r':
                        result += "\\r";
                        break;
                    case '\t':
                        result += "\\t";
                        break;
                    default:
                        if (c < 0x20) {
                            sprintf(unicode_esc, "\\u00%02x", (int)c);
                            result += unicode_esc;
                        }else{
                            result += c;
                        }
                        break;
                }
            }
            //result += "\"";
            return result;
        }
        // TRAE：旧实现保留（已废弃，勿删）
#if 0
        static basic_json parse(const string_t &text) {
            parser p={text, 0};
            /*if (p.src == "null") {
                return p.parse_null();
            }
            if ((p.src == "true") || (p.src == "false")) {
                return p.parse_bool();
            }*/
            basic_json result=std::move<basic_json>(p.parse_value());
            p.skip_whitespace();
            if (p.pos < p.src.length() - 1) {
                p.throw_error("");
                return null;
            }
            return result;
        }
#endif
        // TRAE：解析一个值 → 跳尾部空白 → pos 必须正好到串尾（否则报"多余内容"）
        static basic_json parse(const string_t &text) {
            parser p={text, 0};
            basic_json result = p.parse_value();
            p.skip_whitespace();
            if (p.pos != p.src.size()) {
                p.throw_error("extra data after value");
            }
            return result;
        }

        // 构造函数
        //basic_json();
        basic_json(const basic_json &_other) = default;
        basic_json(basic_json &&_other) = default;
        basic_json(const null_t &_other=nullptr) : m_data(_other) {}
        basic_json(const boolean_t &_other) : m_data(_other) {}
        basic_json(const number_integer64_t &_other) : m_data(_other) {}
        basic_json(const number_unsigned64_t &_other) : m_data(_other) {}
        basic_json(const number_float_t &_other) : m_data(_other) {}
        basic_json(const string_t &_other) : m_data(_other) {}
        basic_json(const object_t &_other) : m_data(_other) {}
        basic_json(const array_t &_other) : m_data(_other) {}
        // 一个顶九个：char/uchar/short/ushort/int/uint/int64/uint64/float 全覆盖
        template<typename T,
                typename std::enable_if_t<is_number_t<T>::value, int> = 0>
        basic_json(T _other) { // TRAE
            if constexpr (std::is_floating_point<T>::value) {
                this->m_data = number_float_t(_other);
            } else if constexpr (std::is_signed<T>::value) {
                this->m_data = number_integer64_t(_other);
            } else {
                this->m_data = number_unsigned64_t(_other);
            }
        }
        basic_json(const char _other[]) : m_data(string_t(_other)) {}
        explicit basic_json(const m_data_t &_other) : m_data(_other) {}

        // 赋值函数
        basic_json &operator=(const basic_json &_other) = default;
        basic_json &operator=(basic_json &&_other) = default;
        basic_json &operator=(const null_t &_other) {
            return (*this) = basic_json(_other);
        }
        basic_json &operator=(const boolean_t &_other) {
            return (*this) = basic_json(_other);
        }
        basic_json &operator=(const number_integer64_t &_other) {
            return (*this) = basic_json(_other);
        }
        basic_json &operator=(const number_unsigned64_t &_other) {
            return (*this) = basic_json(_other);
        }
        basic_json &operator=(const number_float_t &_other) {
            return (*this) = basic_json(_other);
        }
        basic_json &operator=(const string_t &_other) {
            return (*this) = basic_json(_other);
        }
        basic_json &operator=(const object_t &_other) {
            return (*this) = basic_json(_other);
        }
        basic_json &operator=(const array_t &_other) {
            return (*this) = basic_json(_other);
        }
        // operator= 同样一个顶 N 个类
        template<typename T,
                typename std::enable_if_t<is_number_t<T>::value, int> = 0>
        basic_json &operator=(T _other) {
            return (*this) = basic_json(_other);
        }
        basic_json &operator=(const char _other[]) {
            return (*this) = basic_json(_other);
        }

        // 以下这些函数都是判断类型
        bool is_null() const {
            return std::holds_alternative<null_t>(this->m_data);
        }
        bool is_boolean() const {
            return std::holds_alternative<boolean_t>(this->m_data);
        }
        bool is_number_integer() const {
            return std::holds_alternative<number_integer64_t>(this->m_data);
        }
        bool is_number_unsigned() const {
            return std::holds_alternative<number_unsigned64_t>(this->m_data);
        }
        bool is_number_float() const {
            return std::holds_alternative<number_float_t>(this->m_data);
        }
        bool is_number() const {
            return (
                is_number_integer() ||
                is_number_unsigned() ||
                is_number_float()
            );
        }
        bool is_string() const {
            return std::holds_alternative<string_t>(this->m_data);
        }
        bool is_array() const {
            return std::holds_alternative<array_t>(this->m_data);
        }
        bool is_object() const {
            return std::holds_alternative<object_t>(this->m_data);
        }
        value_t type() const {
            return value_t(this->m_data.index());
        }

        // 尝试获取内部值
        template<typename T>
        T *get_ptr() {
            return std::get_if<T>(&(this->m_data));
        }
        template<typename T>
        const T *get_ptr() const {
            return std::get_if<T>(&(this->m_data));
        }
        template<typename T>
        T &get_ref() {
            /*try {
                //
            } catch (const std::exception &e) {
                std::cerr << e.what() << std::endl;
                throw e;
            }*/
            /*if (T *p=std::get_if<T>(&(this->m_data))) {
                return *p;
            }else{
                throw ;
            }*/
            return std::get<T>(this->m_data);
        }
        template<typename T>
        const T &get_ref() const {
            return std::get<T>(this->m_data);
        }
        template<typename T>
        T get() const {
            return std::get<T>(this->m_data);
        }

        /*string_t dump(int indent=-1) const {
            string_t result="";
            const bool &have_ind=(indent>=0);
            result += "{";
            std::visit([](auto &&val){
                using T = std::decay_t<decltype(val)>;
            }, this->m_data);
            result += "}";
            return result;
        }*/
        string_t dump(int indent=-1) const { // 整个作为字符串输出。
            return dump_impl(indent, 0);
        }

        // TRAE：const 版下标只能是只读严格访问（等价 at，查不到就抛）
        // const 承诺不修改，不可能有插入语义
        const basic_json &operator[](const string_t &index) const {
            return this->at(index);
        }
        const basic_json &operator[](const char index[]) const {
            return (*this)[string_t(index)];
        }
        const basic_json &operator[](const size_t &index) const {
            return this->at(index);
        }
        basic_json &operator[](const string_t &index) {
            if (this->is_null()) {
                this->m_data = object_t{};
            }
            object_t *obj=std::get_if<object_t>(&this->m_data);
            if (!(obj)) {
                throw std::runtime_error(
                    "This is NOT an object! (operator[])"
                );
            }
            return (*obj)[index];
        }
        basic_json &operator[](const char index[]) {
            return (*this)[string_t(index)];
        }
        basic_json &operator[](const size_t &index) {
            if (this->is_null()) {
                this->m_data = array_t{};
            }
            array_t *arr=std::get_if<array_t>(&this->m_data);
            if (!(arr)) {
                throw std::runtime_error(
                    "This is not an array! (operator[])"
                );
            }
            if (index >= arr->size()) { // Don't use: j[pow(2, 64) - 1]!!!
                arr->resize(index + 1, basic_json(nullptr));
            }
            return (*arr)[index];
        }
        // TRAE：const 版，照搬非 const 真身（const 自动传播，get_if 得到 const 指针）
        const basic_json *at_ptr(const string_t &index) const {
            const object_t *obj=std::get_if<object_t>(&(this->m_data));
            if (!(obj)) {
                throw std::runtime_error("This is NOT an object! (at_ptr)");
            }
            return (
                (obj->find(index) == obj->end()) ?
                nullptr : &(obj->at(index))
            );
        }
        const basic_json *at_ptr(const char index[]) const {
            return this->at_ptr(string_t(index));
        }
        const basic_json *at_ptr(const size_t &index) const {
            const array_t *arr=std::get_if<array_t>(&(this->m_data));
            if (!(arr)) {
                throw std::runtime_error("This is NOT an array! (at_ptr)");
            }
            return (
                (index < arr->size()) ?
                &(*arr)[index] : nullptr
            );
        }
        basic_json *at_ptr(const string_t &index) {
            /*TRAE 第三层：非 const 版不再重复实现，改为委托 const 真身。
               std::as_const 给 *this 加 const → 走 const 重载 → const_cast 脱掉 const。
               方向必须是"非 const 调 const"，反过来在真正 const 的对象上是 UB。
            object_t *obj=std::get_if<object_t>(&this->m_data);
            if (!(obj)) {
                throw std::runtime_error("This is NOT an object! (at_ptr)");
            }
            return (
                (obj->find(index) == obj->end()) ?
                nullptr : &(obj->at(index))
            );*/
            return const_cast<basic_json *>(
                std::as_const(*this).at_ptr(index)
            );
        }
        basic_json *at_ptr(const char index[]) {
            return this->at_ptr(string_t(index));
        }
        basic_json *at_ptr(const size_t &index) {
            /*TRAE 第三层：委托 const 真身（唯一实现留在下面 const 版）。
            array_t *arr=std::get_if<array_t>(&this->m_data);
            if (!(arr)) {
                //throw std::runtime_error("This is NOT an array! (at)");
                throw std::runtime_error("This is NOT an array! (at_ptr)");
            }
            TRAE 修复：三目条件写反了——越界时反而取元素（UB），合法时反而 nullptr
            return (
                (index >= arr->size()) ?
                &(*arr)[index] : nullptr
            );
            return (
                (index < arr->size()) ?
                &(*arr)[index] : nullptr
            );*/
            return const_cast<basic_json *>(
                std::as_const(*this).at_ptr(index)
            );
        }
        // TRAE：const 版，照搬非 const 真身（map/vector::at 自带 const 重载，返回 const 引用）
        const basic_json &at(const string_t &index) const {
            const object_t *obj=std::get_if<object_t>(&(this->m_data));
            if (!(obj)) {
                throw std::runtime_error("This is NOT an object! (at)");
            }
            if (obj->find(index) == obj->end()) {
                std::stringstream errss;
                errss << "Key \"" << index << "\" not found! ";
                throw std::out_of_range(errss.str());
            }
            return obj->at(index);
        }
        const basic_json &at(const char index[]) const {
            return this->at(string_t(index));
        }
        const basic_json &at(const size_t &index) const {
            const array_t *arr=std::get_if<array_t>(&(this->m_data));
            if (!(arr)) {
                throw std::runtime_error("This is NOT an array! (at)");
            }
            if (index >= arr->size()) {
                std::stringstream errss;
                errss << "Index \"" << index << "\" not found! (at)";
                throw std::out_of_range(errss.str());
            }
            return arr->at(index);
        }
        basic_json &at(const string_t &index) {
            /*TRAE 第三层：委托 const 真身（唯一实现留在下面 const 版）。
            object_t *obj=std::get_if<object_t>(&this->m_data);
            if (!(obj)) {
                throw std::runtime_error("This is NOT an object! (at)");
            }
            if (obj->find(index) == obj->end()) {
                std::stringstream errss;
                errss << "Key \"" << index << "\" not found! ";
                throw std::out_of_range(errss.str());
            }
            return obj->at(index);*/
            return const_cast<basic_json &>(
                std::as_const(*this).at(index)
            );
        }
        basic_json &at(const char index[]) {
            return this->at(string_t(index));
        }
        basic_json &at(const size_t &index) {
            /*TRAE 第三层：委托 const 真身（唯一实现留在下面 const 版）。
            array_t *arr=std::get_if<array_t>(&this->m_data);
            if (!(arr)) {
                throw std::runtime_error("This is NOT an array! (at)");
            }
            if (index >= arr->size()) {
                std::stringstream errss;
                errss << "Index \"" << index << "\" not found! (at)";
                throw std::out_of_range(errss.str());
            }
            return arr->at(index);*/
            return const_cast<basic_json &>(
                std::as_const(*this).at(index)
            );
        }
        boolean_t contains(const string_t &key) const {
            if (this->is_object()) {
                const object_t *obj=std::get_if<object_t>(&(this->m_data));
                return obj->find(key) != obj->end();
            }
            return false;
        }
        boolean_t contains(const char key[]) const {
            return this->contains(string_t(key));
        }
        size_t size() const {
            return std::visit([&](auto &&val) -> size_t{
                using T = std::decay_t<decltype(val)>;
                if constexpr(std::is_same_v<T, array_t>) {
                    const array_t &rval=val;
                    return rval.size();
                }else if constexpr(std::is_same_v<T, object_t>) {
                    const object_t &rval=val;
                    return rval.size();
                }else if constexpr(std::is_same_v<T, string_t>) {
                    const string_t &rval=val;
                    return rval.size();
                }else{
                    return 0;
                }
                //return 0;
            }, this->m_data);
        }
        template<typename T>
        void push_back(const T &val) {
            if (this->is_null()) {
                this->m_data = array_t{};
            }
            if (!(this->is_array())) {
                throw std::runtime_error(
                    "This is NOT an array! (push_back)"
                );
            }
            array_t *arr=std::get_if<array_t>(&(this->m_data));
            arr->push_back(val);
            return;
        }
        template<typename T>
        void push_back(T &&val) {
            if (this->is_null()) {
                this->m_data = array_t{};
            }
            if (!(this->is_array())) {
                throw std::runtime_error(
                    "This is NOT an array! (push_back)"
                );
            }
            array_t *arr=std::get_if<array_t>(&(this->m_data));
            arr->emplace_back(std::forward<T>(val));
            return;
        }
        void erase(const string_t &key) {
            object_t *obj=std::get_if<object_t>(&this->m_data);
            if (!(obj)) {
                throw std::runtime_error("This is NOT an object! (erase)");
            }
            obj->erase(key);
        }
        void erase(const char key[]) {
            this->erase(string_t(key));
        }
        void erase(const size_t &index) {
            array_t *arr=std::get_if<array_t>(&this->m_data);
            if (!(arr)) {
                throw std::runtime_error("This is NOT an array! (erase)");
            }
            /*array_t::iterator it=arr->begin();
            for (size_t i=0;it!=arr->end();i++,it++) {
                if (i == index) {
                    arr->erase(it);
                    break;
                }
            }*/
            if (index >= arr->size()) {
                throw std::out_of_range("Array out of range! (erase)");
            }
            arr->erase(arr->begin() + index);
            return;
        }
        boolean_t empty() const {
            return std::visit([&](auto &&val)->boolean_t{
                using T = std::decay_t<decltype(val)>;
                if constexpr (std::is_same_v<T, null_t>) {
                    return true;
                }else if constexpr (std::is_same_v<T, string_t>) {
                    const string_t &rval=val;
                    return rval.empty();
                }else if constexpr (std::is_same_v<T, array_t>) {
                    const array_t &rval=val;
                    return rval.empty();
                }else if constexpr (std::is_same_v<T, object_t>) {
                    const object_t &rval=val;
                    return rval.empty();
                }else{
                    return false;
                }
                //return false;
            }, this->m_data);
        }

        // Parse
        basic_json &self_parse(const string_t &text) {
            basic_json &rthis=(*this);
            rthis = basic_json::parse(text);
            return rthis;
        }

        class iterator;
        iterator begin() const;
        iterator end() const;
        iterator find() const;

        friend bool operator==(const basic_json &a, const basic_json &b);
        friend bool operator!=(const basic_json &a, const basic_json &b);

        friend std::istream &operator>>(
            std::istream &inputer, basic_json &j
        ) {
            static string_t buffer="";
            inputer >> buffer;
            j.self_parse(buffer);
            return inputer;
        }
        friend std::ostream &operator<<(
            std::ostream &outputer, const basic_json &j
        ) {
            outputer << j.dump(deflt_indent);
            return outputer;
        }

    private:
        // For dump()
        string_t dump_impl(int indent=-1, int depth=0) const { // TRAE
            return std::visit([&](auto&& val) -> string_t {
                using T = std::decay_t<decltype(val)>;
                string_t result="";
                if constexpr (std::is_same_v<T, null_t>) {
                    result = "null";
                } else if constexpr (std::is_same_v<T, boolean_t>) {
                    result = (val ? "true" : "false");
                } else if constexpr (std::is_same_v<T, number_integer64_t> ||
                                    std::is_same_v<T, number_unsigned64_t>) {
                    result = std::to_string(val);
                } else if constexpr (std::is_same_v<T, number_float_t>) {
                    std::stringstream ss;
                    ss << std::setprecision(max_floats) << val;
                    result = ss.str();
                    if (result.find(".") == string_t::npos) {
                        result += ".0";
                    }
                } else if constexpr (std::is_same_v<T, string_t>) {
                    result = "\"" + escape_string(val) + "\"";
                } else if constexpr (std::is_same_v<T, array_t>) {
                    const array_t &rval=val;
                    if (rval.empty()) {
                        result = "[]";
                    }else{
                        string_t out = "[";
                        for (size_t i = 0; i < rval.size(); ++i) {
                            if (i) out += ",";
                            if (indent >= 0) {
                                out += "\n";
                                out += string_t(
                                    (depth + 1) * indent, ' '
                                );
                            }
                            out += rval[i].dump_impl(
                                indent, depth + 1
                            ); // 递归！
                        }
                        if (indent >= 0) {
                            out += "\n";
                            out += string_t(
                                depth * indent, ' '
                            );
                        }
                        result = out + "]";
                    }
                } else if constexpr (std::is_same_v<T, object_t>) {
                    const object_t &rval=val;
                    if (rval.empty()) {
                        result = "{}";
                    }else{
                        string_t out = "{";
                        bool first = true;
                        for (auto& [
                            key,
                            value
                        ] : rval) {
                            if (!first) out += ",";
                            first = false;
                            if (indent >= 0) {
                                out += "\n";
                                out += string_t(
                                    (depth + 1) * indent, ' '
                                );
                            }
                            out += "\"" + escape_string(key) + "\":" + (
                                (indent >= 0) ? " " : ""
                            ) + value.dump_impl(
                                indent, depth + 1
                            ); // 递归！
                        }
                        if (indent >= 0) {
                            out += "\n";
                            out += string_t(
                                depth * indent, ' '
                            );
                        }
                        result = out + "}";
                    }
                }else{
                    result = "{}";
                }
                return result;
            }, this->m_data);
        }
    };
    inline int basic_json::deflt_indent=-1;
    inline int basic_json::max_floats=15;
    inline const basic_json basic_json::null=nullptr;
    using json = basic_json;
}

#endif /* WDDJSON_HPP */
