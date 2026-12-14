#pragma once

#include <simant/resources.hpp>

#include <map>
#include <string_view>

namespace simant::resources {

struct Rgba {
    Byte r{}, g{}, b{}, a{255};
    bool operator==(const Rgba&) const = default;
};

struct ArtFrame {
    int width{}, height{};
    int dx{}, dy{}; // add to anchor, including negative cursor hotspot
    std::vector<Rgba> pixels;
    Bytes invert; // if present, one byte per pixel, 1 means invert destination
};

// Policy of the selected drawing. A composite card resolves each illustration separately.
enum class ArtSource { dos, vga, native }; // DOS, Windows with VGA inks, Windows native

using Frames = std::vector<ArtFrame>;

// Immutable after loading. The order and meaning of states are in windows-interface.md.
class Artwork {
  public:
    Artwork(); // SIMANT_ASSETS and optional SIMANT_WINDOWS_ASSETS
    explicit Artwork(const std::filesystem::path& dos, std::filesystem::path windows = {});
    ArtSource source(std::string_view identity) const;
    const Frames& at(std::string_view identity) const;
    const Font& font(std::string_view identity) const;
    const auto& entries() const { return images; }
    // Existing content, lesson and Help keys, independent of bitmap supplier.
    const Frames& illustration(int key) const;
    const Frames& help(std::string_view stream) const;
    const ArtFrame& card(int article) const;

  private:
    std::map<std::string, ArtSource, std::less<>> sources;
    std::map<std::string, Frames, std::less<>> images;
    std::map<std::string, Font, std::less<>> fonts;
    std::map<int, std::string> illustrations, articles;
    std::map<std::string, std::string, std::less<>> streams;
};

} // namespace simant::resources
