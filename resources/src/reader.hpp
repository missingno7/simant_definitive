#pragma once

#include <simant/resources.hpp>

#include <algorithm>
#include <string_view>

namespace simant::resources::detail {

struct Reader {
    View data;
    std::filesystem::path file;
    std::optional<Key> key = {};

    void require(bool valid, const char* expected) const {
        if (!valid) throw Error(file, key, expected);
    }
    void end() const { require(data.empty(), "end of record"); }

    View take(std::size_t n) {
        if (n > data.size())
            throw Error(file, key, std::to_string(n) + " bytes, only " +
                        std::to_string(data.size()) + " remain");
        const auto result = data.first(n);
        data = data.subspan(n);
        return result;
    }
    Reader part(std::size_t n) { return {take(n), file, key}; }
    Reader from(std::size_t offset) const {
        require(offset <= data.size(), "offset within input");
        return {data.subspan(offset), file, key};
    }
    Bytes bytes(std::size_t n) {
        auto s = take(n);
        return {s.begin(), s.end()};
    }
    Bytes rest() { return bytes(data.size()); }
    Byte peek() const {
        require(!data.empty(), "a byte");
        return data.front();
    }
    Byte byte() { return take(1).front(); }
    Word le() {
        auto s = take(2);
        return static_cast<Word>(s[0] | (s[1] << 8));
    }
    Word be() {
        auto s = take(2);
        return static_cast<Word>((s[0] << 8) | s[1]);
    }
    SignedWord sle() { return static_cast<SignedWord>(le()); }
    SignedWord sbe() { return static_cast<SignedWord>(be()); }
    std::uint32_t le32() {
        const auto lo = le();
        return lo | (std::uint32_t{le()} << 16);
    }
    std::uint32_t be32() {
        const auto hi = be();
        return (std::uint32_t{hi} << 16) | be();
    }
    Bytes cstring() {
        const auto it = std::find(data.begin(), data.end(), 0);
        require(it != data.end(), "NUL-terminated string");
        auto text = bytes(static_cast<std::size_t>(it - data.begin()));
        take(1);
        return text;
    }
    void tag(const char* signature) {
        const std::string_view expected(signature);
        auto s = take(expected.size());
        require(std::equal(s.begin(), s.end(), expected.begin()), expected.data());
    }
};

Bytes load(const std::filesystem::path& file);
Bytes lzss(Reader input, Word length);
Value payload(Reader r);
Value graphic(Reader r);
Font font(Reader r);
Config config(Reader r);

} // namespace simant::resources::detail
