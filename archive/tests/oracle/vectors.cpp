#include "simant/oracle/runner.hpp"

#include <cstdlib>
#include <fstream>
#include <iostream>

namespace {
namespace fs = std::filesystem;
using namespace simant::oracle;
using std::string;

struct Counts {
    std::size_t passed = 0, failed = 0, skipped = 0;
    void print(std::ostream& out) const {
        out << " passed " << passed << ", failed " << failed << ", non-portable skipped " << skipped;
    }
    void json(std::ostream& out) const {
        out << "\"passed\":" << passed << ",\"failed\":" << failed << ",\"skipped\":" << skipped;
    }
};

void quote(std::ostream& out, const string& name) {
    constexpr char hex[] = "0123456789abcdef";
    out << '"';
    for (char c : name) {
        auto n = static_cast<unsigned char>(c);
        if (n < 32) out << "\\u00" << hex[n >> 4] << hex[n & 15];
        else {
            if (c == '"' || c == '\\') out << '\\';
            out << c;
        }
    }
    out << '"';
}

void names(std::ostream& out, const std::set<string>& list) {
    out << '[';
    bool first = true;
    for (auto& name : list) {
        if (!first) out << ',';
        first = false;
        quote(out, name);
    }
    out << ']';
}

struct Report {
    std::map<string, Counts> functions;
    std::set<string> absent, unbound;
    Counts total;

    void run(const string& name, const Json& file) {
        if (file.at("schema").str() != "simant-function-vectors-v1" ||
            file.at("function").str() != name || file.at("cases").array().empty())
            throw std::runtime_error("invalid vector file for " + name);
        auto& counts = functions[name];
        for (auto& test : file.at("cases").array()) {
            if (!test.at("portable").boolean()) {
                ++counts.skipped;
                continue;
            }
            auto result = run_case(name, test);
            if (result.divergence.empty()) ++counts.passed;
            else {
                ++counts.failed;
                unbound.insert(result.unbound.begin(), result.unbound.end());
                std::cout << name << " " << test.at("id").str() << ": " << result.divergence << '\n';
            }
        }
        total.passed += counts.passed;
        total.failed += counts.failed;
        total.skipped += counts.skipped;
        std::cout << name;
        counts.print(std::cout);
        std::cout << '\n';
    }

    void print() const {
        std::cout << "Total " << functions.size() << " implemented functions,";
        total.print(std::cout);
        std::cout << "\nNot implemented (" << absent.size() << ") ";
        names(std::cout, absent);
        std::cout << "\nUnbound names (" << unbound.size() << ") ";
        names(std::cout, unbound);
        std::cout << '\n';
    }

    void write(const fs::path& path) const {
        std::ofstream out(path);
        out << "{\"implemented\":" << functions.size() << ',';
        total.json(out);
        out << ",\"not_implemented_count\":" << absent.size()
            << ",\"unbound_count\":" << unbound.size() << ",\"not_implemented\":";
        names(out, absent);
        out << ",\"unbound\":";
        names(out, unbound);
        out << ",\"functions\":{";
        bool first = true;
        for (auto& [name, counts] : functions) {
            if (!first) out << ',';
            first = false;
            quote(out, name);
            out << ":{";
            counts.json(out);
            out << '}';
        }
        out << "}}\n";
        out.close();
        if (!out) throw std::runtime_error("cannot write summary " + path.string());
    }
};

int run(int argc, char** argv) {
    fs::path dir, summary;
    std::set<string> filters;
    for (int i = 1; i < argc; ++i) {
        string arg = argv[i];
        if (arg == "--summary" || arg == "--function") {
            if (++i == argc) throw std::runtime_error("missing value for " + arg);
            if (arg == "--summary") summary = argv[i];
            else filters.insert(argv[i]);
        } else if (arg.starts_with("--")) throw std::runtime_error("unknown option " + arg);
        else if (dir.empty()) dir = arg;
        else filters.insert(arg);
    }
    if (dir.empty()) {
        if (auto* env = std::getenv("SIMANT_VECTORS"); env && *env) dir = env;
        else dir = fs::path(SIMANT_ROOT) / "../simant_recon/build/current/handoff/vectors";
    }
    if (!fs::exists(dir / "manifest.json")) {
        std::cout << "Vector package absent at " << dir << " (set SIMANT_VECTORS)\n";
        return 77;
    }
    auto manifest = read_json(dir / "manifest.json");
    if (manifest.at("schema").str() != "simant-function-vectors-manifest-v1")
        throw std::runtime_error("unsupported manifest schema");
    Report report;
    auto pending = filters;
    for (auto& [file, hash] : manifest.at("files").object()) {
        if (file == "coverage.json") continue;
        fs::path path(file);
        if (path.has_parent_path() || path.extension() != ".json")
            throw std::runtime_error("invalid function file " + file);
        auto name = path.stem().string();
        if (!filters.empty() && !filters.contains(name)) continue;
        pending.erase(name);
        if (!implemented(name)) report.absent.insert(name);
        else report.run(name, read_json(dir / path));
    }
    if (!pending.empty()) throw std::runtime_error("no vector file for " + *pending.begin());
    if (report.functions.empty() && report.absent.empty()) throw std::runtime_error("empty package");
    report.print();
    if (!summary.empty()) report.write(summary);
    return report.total.failed ? 1 : 0;
}
}  // namespace

int main(int argc, char** argv) {
    try {
        return run(argc, argv);
    } catch (const std::exception& e) {
        std::cerr << "vectors: " << e.what() << '\n';
        return 1;
    }
}
