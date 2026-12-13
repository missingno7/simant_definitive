#pragma once

#include "simant/resources.hpp"
#include "simant/text.hpp"

namespace simant::resources {
std::array<std::int16_t, 64> decode_sine(const Database& shared);
// The graphics database supplies six of the tutorial texts.
std::shared_ptr<const Content> decode_content(const Database& shared, const Database& graphics);
}  // namespace simant::resources
