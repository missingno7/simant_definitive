#pragma once
/* RmlUi backend notice
MIT License

Copyright (c) 2008-2014 CodePoint Ltd, Shift Technology Ltd, and contributors
Copyright (c) 2019-2026 The RmlUi Team, and contributors

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/
#include <RmlUi/Core.h>
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <functional>
#include <utility>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace ui {
inline void require(bool ok, const std::string& message) {
    if (!ok) throw std::runtime_error(message);
}
inline void check(bool ok) {
    if (!ok) throw std::runtime_error(SDL_GetError());
}

struct System final : Rml::SystemInterface {
    double offset = 0;
    bool errors = false;
    double GetElapsedTime() override { return SDL_GetTicksNS() * 1e-9 + offset; }
    bool LogMessage(Rml::Log::Type level, const Rml::String& message) override {
        if (level <= Rml::Log::LT_WARNING) {
            std::cerr << message << '\n';
            errors = true;
        }
        return true;
    }
};

struct Canvas final : Rml::Element {
    using Element::Element;
    std::function<void()> paint;
    void OnRender() override { paint(); }
};

inline SDL_Rect box(Rml::Element* element) {
    auto p = element->GetAbsoluteOffset();
    auto size = element->GetBox().GetSize();
    return {int(std::round(p.x)), int(std::round(p.y)), int(std::round(size.x)), int(std::round(size.y))};
}

struct Texture {
    SDL_Texture* object = nullptr;
    ~Texture() { SDL_DestroyTexture(object); }
    void upload(SDL_Renderer* renderer, int w, int h, const void* pixels) {
        if (!object || object->w != w || object->h != h) {
            SDL_DestroyTexture(object);
            object = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, w, h);
            check(object);
            check(SDL_SetTextureScaleMode(object, SDL_SCALEMODE_NEAREST));
            check(SDL_SetTextureBlendMode(object, SDL_BLENDMODE_NONE));
        }
        check(SDL_UpdateTexture(object, nullptr, pixels, w * 4));
    }
};

// SDL3 software adaptation of RmlUi 6.3 Backends/RmlUi_Renderer_SDL.cpp (MIT).
// Geometry is owned by RmlUi. Convert premultiplied colours for SDL's standard
// software blending, and keep glyphs at their native atlas resolution.
struct Renderer final : Rml::RenderInterface {
    SDL_Surface* surface;
    SDL_Renderer* renderer;
    SDL_Rect clip{};
    bool clipping = false;
    std::uint64_t uploads = 0;
    struct Mesh { Rml::Span<const Rml::Vertex> vertices; Rml::Span<const int> indices; };
    std::vector<SDL_Vertex> buffer;

    Renderer(int w, int h) {
        surface = SDL_CreateSurface(w, h, SDL_PIXELFORMAT_RGBA32);
        check(surface);
        renderer = SDL_CreateSoftwareRenderer(surface);
        check(renderer);
        check(SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND));
    }
    ~Renderer() {
        SDL_DestroyRenderer(renderer);
        SDL_DestroySurface(surface);
    }
    Rml::CompiledGeometryHandle CompileGeometry(Rml::Span<const Rml::Vertex> v, Rml::Span<const int> i) override {
        return reinterpret_cast<Rml::CompiledGeometryHandle>(new Mesh{v, i});
    }
    void ReleaseGeometry(Rml::CompiledGeometryHandle id) override { delete reinterpret_cast<Mesh*>(id); }
    void RenderGeometry(Rml::CompiledGeometryHandle id, Rml::Vector2f offset, Rml::TextureHandle texture) override {
        auto [v, indices] = *reinterpret_cast<Mesh*>(id);
        buffer.resize(v.size());
        for (size_t i = 0; i < v.size(); ++i) {
            auto pos = v[i].position + offset;
            auto c = v[i].colour;
            float a = c.alpha ? 1.f / c.alpha : 0;
            buffer[i] = {{std::round(pos.x), std::round(pos.y)},
                         {a*c.red, a*c.green, a*c.blue, c.alpha/255.f},
                         {v[i].tex_coord.x, v[i].tex_coord.y}};
        }
        check(SDL_RenderGeometry(renderer, reinterpret_cast<SDL_Texture*>(texture), buffer.data(),
                                 int(v.size()), indices.data(), int(indices.size())));
    }
    void EnableScissorRegion(bool enable) override {
        clipping = enable;
        check(SDL_SetRenderClipRect(renderer, enable ? &clip : nullptr));
    }
    void SetScissorRegion(Rml::Rectanglei region) override {
        clip = {region.Left(), region.Top(), region.Width(), region.Height()};
        if (clipping) EnableScissorRegion(true);
    }
    Rml::TextureHandle LoadTexture(Rml::Vector2i&, const Rml::String& path) override {
        throw std::runtime_error("No image loader for " + path);
    }
    Rml::TextureHandle GenerateTexture(Rml::Span<const Rml::byte> source, Rml::Vector2i size) override {
        std::vector<uint8_t> rgba(source.begin(), source.end());
        for (size_t i = 0; i < rgba.size(); i += 4)
            if (auto a = rgba[i+3])
                for (int j = 0; j < 3; ++j) rgba[i+j] = rgba[i+j]*255/a;
        Texture atlas;
        atlas.upload(renderer, size.x, size.y, rgba.data());
        check(SDL_SetTextureBlendMode(atlas.object, SDL_BLENDMODE_BLEND));
        uploads += source.size();
        return reinterpret_cast<Rml::TextureHandle>(std::exchange(atlas.object, nullptr));
    }
    void ReleaseTexture(Rml::TextureHandle id) override { SDL_DestroyTexture(reinterpret_cast<SDL_Texture*>(id)); }

    void draw(Texture& texture, SDL_Rect area, const std::vector<uint8_t>& pixels, bool changed) {
        if (changed) {
            texture.upload(renderer, area.w, area.h, pixels.data());
            uploads += pixels.size();
        }
        SDL_FRect target{float(area.x), float(area.y), float(area.w), float(area.h)};
        check(SDL_RenderTexture(renderer, texture.object, nullptr, &target));
    }
};
} // namespace ui
