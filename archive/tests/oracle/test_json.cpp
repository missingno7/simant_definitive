#include "check.hpp"
#include "simant/oracle/json.hpp"

using namespace simant::oracle;

int main() {
    auto j = parse(R"({"key":[null,true,false,-2147483648,4294967295,1.25e+2,"\\\"\/\b\f\n\r\t\u00e9\u20ac\ud83d\udc1c"]})", "ok");
    auto& a = j.at("key").array();
    CHECK(a[0].null() && a[1].boolean() && !a[2].boolean());
    CHECK(a[3].integer() == -2147483648LL && a[4].integer() == 4294967295LL);
    CHECK(std::get<double>(a[5].value) == 125);
    CHECK(a[6].str() == "\\\"/\b\f\n\r\t\xc3\xa9\xe2\x82\xac\xf0\x9f\x90\x9c");
    CHECK(parse(" \r\n \"\xc3\xa9\" \t", "ok").str() == "\xc3\xa9");
    for (auto bad : {"", "[", "null true", "01", "-", "+1", "3.", "3e-", "NaN",
                     "9223372036854775808", "1e9999", "[1,]", "[1 2]", "{x:2}", "{\"x\" 1}",
                     "{\"a\":1,\"\\u0061\":2}", "\"\x01\"", "\"\xc0\x80\"", "\"\xed\xa0\x80\"",
                     "\"\xf4\x90\x80\x80\"", "\"\xe0\"", "\"\\x\"", "\"\\u123z\"",
                     "\"\\ud800\"", "\"\\udc00\"", "\"\\ud800\\u0000\"", "\"abc"}) {
        try {
            parse(std::string("\n ") + bad, "invalid.json");
            CHECK(false);
        } catch (const std::runtime_error& e) {
            CHECK(std::string_view(e.what()).starts_with("invalid.json:2:"));
        }
    }
    return simant_test::result();
}
