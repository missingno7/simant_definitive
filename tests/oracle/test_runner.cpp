#include "check.hpp"
#include "simant/oracle/runner.hpp"
#include "simant/presentation.hpp"
#include "simant/random.hpp"

using namespace simant;
using namespace simant::oracle;

namespace {

// simant_recon handoff generator 1.0, PickupFoodB.json, PickupFoodB-001.
// Omit execution coverage metadata. Keep this control runnable without a package.
const char* pickup = R"({
    "id":"PickupFoodB-001","portable":true,
    "arguments":[{"name":"x","type":"i16","value":20},{"name":"y","type":"i16","value":20}],
    "pre":[{"index":0,"name":"FoodB","type":"i16","values":[1]},
           {"index":1300,"name":"MapB","type":"u8","values":[16]}],
    "post":[{"index":0,"name":"FoodB","type":"i16","values":[0]},
            {"index":1300,"name":"MapB","type":"u8","values":[3]}],
    "unchanged_writes":[], "effects":[], "outputs":{}, "return":null, "return_type":"void",
    "rng_before":{"R":3735928559,"S":48879},"rng_after":{"R":3735928559,"S":26155},
    "draws":[{"mask":7,"primitive":"SRand8","result":3,"stream":"S"}]
})";

Json& field(Json& j, const char* key) { return std::get<Json::Object>(j.value).at(key); }
Json::Array& items(Json& j, const char* key) {
    return std::get<Json::Array>(field(j, key).value);
}

void controls() {
    auto original = parse(pickup, "PickupFoodB-001");
    auto compare = [](const Json& j) { return run_case("PickupFoodB", j).divergence; };
    CHECK(compare(original).empty());

    auto changed = original;
    items(items(changed, "post")[1], "values")[0].value = std::int64_t{4};
    CHECK(compare(changed) == "state MapB[1300] expected 4, actual 3");

    changed = original;
    field(items(changed, "draws")[0], "result").value = std::int64_t{6};
    CHECK(compare(changed).starts_with("draw[0] expected S SRand8 mask=7 result=6, actual S SRand8"));

    changed = original;
    items(items(changed, "pre")[0], "values")[0].value = std::int64_t{2};
    CHECK(compare(changed) == "state FoodB[0] expected 0, actual 1");

    changed = original;
    items(changed, "post").pop_back();
    CHECK(compare(changed) == "unexpected write MapB[1300] expected 16, actual 3");

    changed = original;
    field(field(changed, "rng_after"), "R").value = std::int64_t{1};
    CHECK(compare(changed) == "rng_after.R expected 1, actual 3735928559");
    items(changed, "unchanged_writes").push_back(items(original, "post")[0]);
    items(changed, "post").erase(items(changed, "post").begin());
    CHECK(compare(changed).starts_with("unexpected write FoodB[0]"));

    changed = original;
    items(changed, "effects").push_back(parse(
        R"({"callee":"Feedback","arguments":[],"supplied":{}})", "extra"));
    CHECK(compare(changed).starts_with("effect[0] effect not reported"));
    items(changed, "draws").clear();
    CHECK(compare(changed).starts_with("draw[0]"));
    field(items(changed, "post")[0], "name").value = std::string("Absent");
    CHECK(compare(changed) == "unbound name Absent");
    CHECK(compare(original).empty());

    changed = original;
    std::get<Json::Object>(items(changed, "post")[1].value)["field"].value = std::string("missing");
    CHECK(compare(changed) == "unbound name MapB.missing");
}

void hooks() {
    Game g;
    CHECK_FAULT(seed_sim(g));
    CHECK_FAULT(seed_runtime(g));
    CHECK_FAULT(keyboard_flags(std::nullopt));
    auto seed = parse(R"({
        "portable":true,"arguments":[],"pre":[],"post":[],"unchanged_writes":[],
        "rng_before":{"S":1,"R":0},"rng_after":{"S":14160,"R":0},"draws":[],
        "effects":[{"callee":"TickCount","arguments":[],"supplied":{"return":1}}],
        "outputs":{},"return":null,"return_type":"void","extension":{}
    })", "seed");
    CHECK(run_case("SeedSRand", seed).divergence.empty());
    field(field(items(seed, "effects")[0], "supplied"), "return").value = std::int64_t{2};
    CHECK(run_case("SeedSRand", seed).divergence.starts_with("rng_after.S"));
    field(items(seed, "effects")[0], "callee").value = std::string("Unknown");
    CHECK(run_case("SeedSRand", seed).divergence.starts_with("effect[0]"));
}

}  // namespace

int main() {
    controls();
    hooks();
    return simant_test::result();
}
