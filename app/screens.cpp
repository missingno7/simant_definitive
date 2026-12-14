#include "app.hpp"

namespace frontend {
// Picture fragments used in the selected title composition. Keep art at native integer scales.
void App::picture(int id, Rect crop, int factor) {
    auto it = pictures.find(id);
    if (it == pictures.end()) {
        auto& image =
            std::get<resources::Picture>(assets.graphics.at(2, resources::SignedWord(id)).value).image;
        auto& palette = std::get<resources::Palette>(assets.graphics.at(15, 0).value).values;
        std::vector<render::Pixel> rgba;
        for (auto index : image.pixels) {
            auto channel = [&](size_t k) {
                return Uint8((palette.at(size_t(index) * 3 + k) >> 2) * 255 / 63);
            };
            rgba.push_back(index == 255 ? render::Pixel{0, 0, 0, 0}
                                        : render::Pixel{channel(0), channel(1), channel(2)});
        }
        Texture t(SDL_CreateTexture(ui.renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC,
                                    image.width, image.height),
                  SDL_DestroyTexture);
        check(bool(t));
        check(SDL_SetTextureScaleMode(t.get(), SDL_SCALEMODE_NEAREST));
        check(SDL_UpdateTexture(t.get(), nullptr, rgba.data(), image.width * 4));
        it = pictures.emplace(id, std::move(t)).first;
    }
    SDL_FRect src{float(crop.x), float(crop.y), float(crop.w), float(crop.h)};
    ui.canvas(pixels(crop.w * factor), pixels(crop.h * factor), [this, src, t = it->second.get()](Rect r) {
        SDL_FRect dst{float(r.x), float(r.y), float(r.w), float(r.h)};
        check(SDL_RenderTexture(ui.renderer, t, &src, &dst));
    });
}

void App::title() {
    ui.canvas(grow, grow, [this](Rect) { world.draw(ui, game, actor, {}, true); });
    auto layout = ui.row(pixels(ui.width), pixels(ui.height), ui.scale < 100 ? 16 : ui.compact() ? 48 : 80);
    layout.layout.childAlignment = center;
    int k = std::max(1, ui.px(510) / 510);
    CLAY (ui.floating(layout, {0, 0})) {
        auto logo = ui.column();
        logo.layout.childAlignment.x = CLAY_ALIGN_X_CENTER;
        CLAY (logo) {
            picture(2000, {1, 1, 510, 171}, k);
            picture(2001, {1, 0, 510, 199}, k);
        }
        CLAY (ui.card("start", ui.tr("title"), 560)) {
            ui.text(ui.tr("edition"), 14, amber, true);
            ui.text(ui.tr("choose"), 32, bone, true);
            for (String id : {"quick", "full"}) {
                bool quick = id == "quick";
                auto b = ui.row(grow, ui.fixed(132), 18, 16);
                CLAY (ui.control({id, ui.tr(id)}, b)) {
                    picture(2500, quick ? Rect{176, 26, 63, 63} : Rect{102, 95, 63, 63},
                            std::max(1, ui.px(98) / 63));
                    CLAY (ui.column(grow, fit, 6)) {
                        ui.text(ui.tr(id), 22, bone, true);
                        ui.paragraph(ui.tr(id + "Story"), ui.px(330), 16);
                    }
                    ui.text("›", 24, amber, true);
                }
            }
            CLAY (ui.row(grow, ui.fixed(46))) {
                ui.choices(Role::segment, {"en", "cs"}, ui.tr.czech ? "cs" : "en");
                space();
                ui.button({"quit", ui.tr("quit")});
            }
        }
    }
}

void App::preferences() {
    ui.modal();
    auto dock = ui.dock(ui.tr("menu"), 390, float(panelTime) / 160);
    dock.layout.sizing.height = pixels(world.area.h);
    CLAY (ui.floating(dock, {world.area.w, world.area.y})) {
        ui.text(ui.tr("menu"), 28, bone, true);
        ui.button({"resume", ui.tr("resume"), Role::button, true}, grow, 44);
        ui.text(ui.tr("language"), 16, bone, true);
        ui.choices(Role::segment, {"en", "cs"}, ui.tr.czech ? "cs" : "en");
        CLAY (ui.row(grow, fit, 10)) {
            ui.text(ui.tr("scale"), 16, bone, true);
            space();
            ui.text(std::to_string(ui.scale) + "%", 15, blue, true);
        }
        ui.slider("scale", ui.tr("scale"), ui.scale / 25, 3, maxScale / 25);
        ui.button({"auto", ui.tr("auto"), Role::toggle, !scaleSetting});
        if (!confirm) {
            ui.text(ui.tr("controls"), 16, bone, true);
            ui.paragraph(ui.tr("hints"), ui.px(340), 15);
            ui.paragraph(ui.tr("keys"), ui.px(340), 15);
            space();
            ui.button({"end", ui.tr("end")}, grow, 40);
        } else {
            ui.paragraph(ui.tr("confirm"), ui.px(340));
            ui.button({"back", ui.tr("back")}, grow);
            ui.button({"return", ui.tr("return")}, grow);
        }
    }
}

void App::decision() {
    ui.modal();
    auto d = *state.decision;
    bool relocate = d.kind == Decision::Kind::relocation;
    bool result = d.kind == Decision::Kind::result;
    String label = ui.tr(relocate           ? "relocate"
                         : !result          ? "payoff"
                         : game.black_won() ? "victory"
                                            : "defeat");
    answers.clear();
    auto shade = ui.column(pixels(ui.width), pixels(ui.height));
    shade.backgroundColor = {10, 8, 6, 170};
    shade.layout.childAlignment = center;
    CLAY (ui.floating(shade, {0, 0}, 4)) {
        CLAY (ui.card("decision", label, 480)) {
            ui.text(ui.tr(state.type == GameType::quick ? "quick" : "full"), 16, amber, true);
            ui.text(label, 30, bone, true);
            if (!resultText.empty()) ui.paragraph(resultText, ui.px(430), 18, bone);
            if (relocate) {
                auto yard = game.yard();
                std::vector<String> options;
                for (int y = 0; y < 16; ++y)
                    for (int x = 0; x < 12; ++x) {
                        Relocate move{d.id, {x, y}};
                        if (game.can(move) != Admission::allowed) continue;
                        auto patch = yard[size_t(x)][size_t(y)];
                        options.push_back(ui.tr(patch.house ? "house" : "yard") + "  " +
                                          std::to_string(x + 1) + ", " + std::to_string(y + 1) + "     " +
                                          ui.tr("black") + " " + std::to_string(patch.black) + "    " +
                                          ui.tr("red") + " " + std::to_string(patch.red));
                        answers.push_back(move);
                    }
                ui.list("answer", ui.tr("patch"), options, page, 7);
                if (options.size() > 7)
                    CLAY (ui.row(grow, fit, 8)) {
                        ui.button({"prev", ui.tr("prev"), Role::button, false, page == 0});
                        space();
                        ui.button({"next", ui.tr("next"), Role::button, false,
                                   (page + 1) * 7 >= int(options.size())});
                    }
            } else if (result) {
                auto stats = game.statistics();
                ui.text(ui.tr("score") + "   " + std::to_string(stats.score), 20, muted, true);
                ui.text(assets.lineAt(1900, stats.rating_index), 18, bone, true);
                ui.button({"return", ui.tr("return"), Role::button, true}, grow, 46);
            } else {
                answers.push_back(Acknowledge{d.id});
                ui.button({"answer0", ui.tr("continue"), Role::button, true}, grow, 46);
            }
        }
    }
}
} // namespace frontend
