#include "simant/oracle/json.hpp"

#include <charconv>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace simant::oracle {
namespace {

template<class T>
const T& as(const Json& j, const char* type) {
    if (auto* p = std::get_if<T>(&j.value)) return *p;
    throw std::runtime_error(std::string("expected JSON ") + type);
}

class Reader {
    std::string_view s, file;
    std::size_t pos = 0;

    [[noreturn]] void error(const char* message) const {
        std::size_t line = 1, column = 1;
        for (std::size_t i = 0; i < pos; ++i) {
            if (s[i] == '\n') {
                ++line;
                column = 1;
            } else ++column;
        }
        throw std::runtime_error(std::string(file) + ":" + std::to_string(line) + ":" +
                                 std::to_string(column) + ": " + message);
    }

    char peek() const { return pos < s.size() ? s[pos] : '\0'; }
    bool take(char c) {
        if (peek() != c) return false;
        ++pos;
        return true;
    }
    void space() {
        while (take(' ') || take('\t') || take('\r') || take('\n')) {}
    }
    unsigned hex4() {
        unsigned n = 0;
        for (int i = 0; i < 4; ++i) {
            char c = peek();
            n *= 16;
            if (c >= '0' && c <= '9') n += unsigned(c - '0');
            else if (c >= 'a' && c <= 'f') n += unsigned(c - 'a') + 10;
            else if (c >= 'A' && c <= 'F') n += unsigned(c - 'A') + 10;
            else error("invalid Unicode escape");
            ++pos;
        }
        return n;
    }
    void unicode(std::string& out) {
        unsigned cp = hex4();
        if (cp >= 0xd800 && cp <= 0xdbff) {
            if (!take('\\') || !take('u')) error("missing low surrogate");
            unsigned low = hex4();
            if (low < 0xdc00 || low > 0xdfff) error("invalid low surrogate");
            cp = 0x10000 + ((cp - 0xd800) << 10) + low - 0xdc00;
        } else if (cp >= 0xdc00 && cp <= 0xdfff) error("lone low surrogate");
        if (cp < 128) {
            out += char(cp);
            return;
        }
        unsigned shift = cp < 0x800 ? 6u : cp < 0x10000 ? 12u : 18u;
        out += char((shift == 6 ? 0xc0u : shift == 12 ? 0xe0u : 0xf0u) | (cp >> shift));
        while (shift) {
            shift -= 6;
            out += char(0x80 | ((cp >> shift) & 63));
        }
    }
    std::string string() {
        if (!take('"')) error("expected string");
        std::string out;
        while (!take('"')) {
            if (pos == s.size()) error("unterminated string");
            if (take('\\')) {
                if (take('u')) unicode(out);
                else {
                    constexpr std::string_view escapes = "\"\\/bfnrt";
                    auto i = escapes.find(peek());
                    if (i == escapes.npos) error("invalid escape");
                    out += "\"\\/\b\f\n\r\t"[i];
                    ++pos;
                }
                continue;
            }
            unsigned c = static_cast<unsigned char>(peek());
            if (c < 32) error("control character in string");
            if (c < 128) {
                out += s[pos++];
                continue;
            }
            if (c < 0xc2 || c > 0xf4) error("invalid UTF-8");
            out += s[pos++];
            unsigned count = c < 0xe0 ? 1u : c < 0xf0 ? 2u : 3u;
            for (unsigned i = 0; i < count; ++i) {
                unsigned b = static_cast<unsigned char>(peek());
                if (b < 0x80 || b > 0xbf || (i == 0 &&
                    ((c == 0xe0 && b < 0xa0) || (c == 0xed && b >= 0xa0) ||
                     (c == 0xf0 && b < 0x90) || (c == 0xf4 && b >= 0x90))))
                    error("invalid UTF-8");
                out += s[pos++];
            }
        }
        return out;
    }
    void digits() {
        if (peek() < '0' || peek() > '9') error("expected digit");
        while (peek() >= '0' && peek() <= '9') ++pos;
    }
    Json number() {
        const auto start = pos;
        take('-');
        if (!take('0')) digits();
        bool real = take('.');
        if (real) digits();
        if (take('E') || take('e')) {
            real = true;
            if (!take('-')) take('+');
            digits();
        }
        auto convert = [&](auto n) {
            const auto end = s.data() + pos;
            auto [p, ec] = std::from_chars(s.data() + start, end, n);
            if (p != end || ec != std::errc{}) error("number out of range");
            return Json{n};
        };
        return real ? convert(0.0) : convert(std::int64_t{});
    }
    Json value(int depth) {
        if (depth > 128) error("nesting limit exceeded");
        space();
        if (take('{')) {
            Json::Object object;
            space();
            if (!take('}')) {
                do {
                    space();
                    auto key = string();
                    space();
                    if (!take(':')) error("expected ':'");
                    if (!object.emplace(std::move(key), value(depth + 1)).second)
                        error("duplicate key");
                    space();
                } while (take(','));
                if (!take('}')) error("expected '}'");
            }
            return Json{std::move(object)};
        }
        if (take('[')) {
            Json::Array array;
            space();
            if (!take(']')) {
                do {
                    array.push_back(value(depth + 1));
                    space();
                } while (take(','));
                if (!take(']')) error("expected ']'");
            }
            return Json{std::move(array)};
        }
        if (peek() == '"') return Json{string()};
        if (peek() == '-' || (peek() >= '0' && peek() <= '9')) return number();
        for (std::string_view word : {"true", "false", "null"}) {
            if (s.substr(pos, word.size()) == word) {
                pos += word.size();
                return word == "null" ? Json{nullptr} : Json{word == "true"};
            }
        }
        error("expected value");
    }

  public:
    Reader(std::string_view text, std::string_view name) : s(text), file(name) {}
    Json read() {
        auto result = value(0);
        space();
        if (pos != s.size()) error("trailing data");
        return result;
    }
};
}  // namespace

bool Json::boolean() const { return as<bool>(*this, "boolean"); }
std::int64_t Json::integer() const { return as<std::int64_t>(*this, "integer"); }
const std::string& Json::str() const { return as<std::string>(*this, "string"); }
const Json::Array& Json::array() const { return as<Array>(*this, "array"); }
const Json::Object& Json::object() const { return as<Object>(*this, "object"); }
const Json* Json::find(std::string_view key) const {
    auto it = object().find(key);
    return it == object().end() ? nullptr : &it->second;
}
const Json& Json::at(std::string_view key) const {
    if (auto* j = find(key)) return *j;
    throw std::runtime_error("missing key '" + std::string(key) + "'");
}
Json parse(std::string_view text, std::string_view file) { return Reader(text, file).read(); }
Json read_json(const std::filesystem::path& file) {
    std::ifstream in(file, std::ios::binary);
    if (!in) throw std::runtime_error("cannot open " + file.string());
    std::ostringstream data;
    data << in.rdbuf();
    if (in.bad()) throw std::runtime_error("cannot read " + file.string());
    return parse(data.view(), file.string());
}

}  // namespace simant::oracle
