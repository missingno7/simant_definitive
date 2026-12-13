#pragma once

#include <span>
#include <string_view>

#include "simant/session.hpp"

namespace simant {

struct SubmenuDomain {
    std::string_view tool, field;
    int resource_id;
};

// Domains in commands.json. Schema and cross-parameter constraints are JSON
// Schema fragments. A field names the fragment of game-model/fields.json.
// The catalogue's schema can be broader than the active caller's choices.
struct CommandParameter {
    std::string_view name, schema;
    std::string_view field{};
    std::string_view bounds{"caller_bounded"}, coverage{"exact"};
    std::span<const SubmenuDomain> contexts{};
};

struct CommandMapping {
    std::string_view id;
    Command command; // fixed selectors only, before supplying parameters and session inputs
    std::span<const CommandParameter> parameters{};
    std::string_view constraints{"[]"};
    constexpr std::string_view purpose() const { return id.substr(0, id.find('.')); }
    // How export parameters map to the native command and its narrower domains.
    std::string_view arguments() const;
};

struct ExcludedCommand {
    std::string_view id, reason;
};

std::span<const CommandMapping> command_catalogue();
std::span<const ExcludedCommand> excluded_commands();

}  // namespace simant
