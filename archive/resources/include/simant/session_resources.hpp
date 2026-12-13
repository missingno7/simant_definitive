#pragma once

#include "simant/resources.hpp"
#include "simant/session.hpp"

namespace simant::resources {

// Six tutorial texts are stored with the artwork. No display configuration is needed.
void prepare_session(Game&, const Database& shared, const Database& graphics,
                     const std::filesystem::path& directory = {});
void prepare_session(Game&, const std::filesystem::path& directory);

}  // namespace simant::resources
