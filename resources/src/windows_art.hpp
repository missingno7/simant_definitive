#pragma once

#include "reader.hpp"
#include <simant/artwork.hpp>

namespace simant::resources::detail {

struct WindowsRecord {
    Key key;
    Bytes body;
};
std::vector<WindowsRecord> windows_records(const std::filesystem::path& dir, const std::string& name);
using Inks = std::array<Rgba, 16>;
Inks windows_palette();
ArtFrame windows_picture(Reader image, bool mono, const Inks& inks = windows_palette());
std::map<int, ArtFrame> help_images(const std::filesystem::path& directory);
std::map<int, ArtFrame> shell_images(const std::filesystem::path& directory);
std::map<int, Font> fixed_fonts(const std::filesystem::path& directory);

} // namespace simant::resources::detail
