#include "simant/catalogue.hpp"
#include "simant/oracle/json.hpp"

#include <cstdlib>
#include <iostream>
#include <set>
#include <stdexcept>

namespace {
using namespace simant;
using namespace simant::oracle;
using std::string;

string field_ref(std::string_view field) {
    return "evidence/semantic/game-model/fields.json#" + string(field);
}

void check_domains(const CommandMapping& mapping, const Json& row) {
    const string id(mapping.id);
    const auto& parameters = row.at("parameters");
    std::set<std::string_view> names;
    for (const auto& p : mapping.parameters) {
        const string label = id + "." + string(p.name);
        if (!names.insert(p.name).second) throw std::runtime_error(label + ": duplicate parameter");
        const auto* actual = parameters.find(p.name);
        if (!actual) throw std::runtime_error(label + ": absent from catalogue");
        if (actual->at("schema") != parse(p.schema, label))
            throw std::runtime_error(label + ": parameter schema changed");
        const auto& bounds = actual->at("bounds");
        if (bounds.at("kind").str() != p.bounds || bounds.at("schema_coverage").str() != p.coverage)
            throw std::runtime_error(label + ": parameter bounds changed");
        const auto* ref = actual->find("domain_ref");
        if (p.field.empty() ? ref != nullptr : !ref || ref->str() != field_ref(p.field))
            throw std::runtime_error(label + ": field domain changed");
        const auto* contexts = actual->find("context_domains");
        if ((contexts ? contexts->object().size() : 0) != p.contexts.size())
            throw std::runtime_error(label + ": submenu count changed");
        for (const auto& context : p.contexts) {
            const auto& item = contexts->at(context.tool);
            if (item.at("domain_ref").str() != field_ref(context.field) ||
                item.at("resource_id").integer() != context.resource_id)
                throw std::runtime_error(label + ": domain changed for " + string(context.tool));
        }
    }
    for (const auto& [key, value] : parameters.object())
        if (!names.contains(key)) throw std::runtime_error(id + ": unmapped parameter " + key);
    if (row.at("parameter_constraints") != parse(mapping.constraints, id))
        throw std::runtime_error(id + ": parameter constraints changed");
}
}  // namespace

int main() try {
    const auto* root = std::getenv("SIMANT_HANDOFF");
    if (!root || !*root) {
        std::cout << "Set SIMANT_HANDOFF to check the command catalogue\n";
        return 77;
    }
    const auto file = std::filesystem::path(root) / "export/commands.json";
    if (!std::filesystem::exists(file)) {
        std::cout << "Command catalogue absent at " << file << '\n';
        return 77;
    }
    const auto document = read_json(file);
    if (document.at("schema").str() != "simant-semantic-export-commands-v1")
        throw std::runtime_error("unsupported command catalogue schema");

    std::map<std::string_view, const CommandMapping*> entries;
    for (const auto& mapping : command_catalogue())
        if (!entries.emplace(mapping.id, &mapping).second)
            throw std::runtime_error("duplicate mapping: " + string(mapping.id));
    for (const auto& e : excluded_commands()) {
        if (e.reason.empty()) throw std::runtime_error("missing exclusion reason: " + string(e.id));
        if (!entries.emplace(e.id, nullptr).second)
            throw std::runtime_error("duplicate or mapped exclusion: " + string(e.id));
    }
    for (const auto& row : document.at("commands").array()) {
        const auto& id = row.at("id").str();
        auto it = entries.find(id);
        if (it == entries.end()) throw std::runtime_error("unaccounted or duplicate command: " + id);
        if (it->second) check_domains(*it->second, row);
        entries.erase(it);
    }
    if (!entries.empty()) throw std::runtime_error("absent from catalogue: " + string(entries.begin()->first));
    std::cout << command_catalogue().size() << " mapped, " << excluded_commands().size() << " excluded\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr << "catalogue: " << e.what() << '\n';
    return 1;
}
