#pragma once
#include "world.hpp"
#include "strings.hpp"
#include <bitset>
#include <string>

namespace ui {
using namespace trial;
using namespace simant;
using L = Label;
using SV = std::string_view;

struct Order {
    Command command;
    SV title, tip, reason;
    bool enabled;
};
struct Data {
    struct Field { SV title; std::string value; };
    struct Record { std::string step; SV change; std::string cell; };
    struct Row { SV title; int black, red; };
    std::vector<Field> fields;
    std::vector<Record> events;
    std::vector<Row> table;
    std::vector<Order> orders;
    std::string identity;
    SV lost;
    std::span<const HistoryPoint> points;
    int first{}, ceiling{};
    void bind(const Session&, Strings, int range, std::bitset<10> shown);
};
}
