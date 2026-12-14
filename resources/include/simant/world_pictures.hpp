#pragma once

#include <simant/artwork.hpp>
#include <simant/engine.hpp>

namespace simant::resources {

// recon: DoCalcTile (src/ui/edit_view.c), ANT_CASTE_* (include/ant_ids.h)
// Occupancy wins over the individual list, even for an orphaned mark.
// Cargo is part of the pose. A carried stone uses the dirt row.
inline unsigned life_row(const Occupant& a) {
    if (a.unnamed_art) return *a.unnamed_art >> 3;
    if (a.caste == Caste::brood) return 0;
    unsigned row;
    switch (a.caste) {
    case Caste::worker:
        row = a.load == Load::egg ? 1 : a.load == Load::none ? 2 : a.load == Load::food ? 3 : 5;
        break;
    case Caste::male: row = 4; break;
    case Caste::soldier:
        row = a.load == Load::none ? 6 : a.load == Load::food ? 7 : 9;
        break;
    case Caste::new_queen: row = 8; break;
    case Caste::replete: row = 10; break;
    case Caste::queen: row = a.part == Segment::tail ? 13 : 12; break;
    case Caste::fight: row = 14; break;
    default: throw std::logic_error("Unknown life tile without art identity");
    }
    return row;
}

inline unsigned life_slot(const Occupant& a) {
    if (a.unnamed_art) return *a.unnamed_art;
    if (a.caste == Caste::brood) return static_cast<unsigned>(a.brood_phase.value_or(0));
    if (!a.heading) throw std::logic_error("Missing heading for occupied life tile");
    if (a.caste == Caste::soldier && a.load == Load::egg)
        throw std::logic_error("No soldier with egg in Life banks");
    return life_row(a) * 8 + static_cast<unsigned>(*a.heading);
}

// Borrow one immutable Artwork. No drawing or renderer dependency.
// recon: edit_prepare_life_tiles, edit_compose_life_tile, DrawSpider (src/ui/edit_view.c)
class WorldPictures {
  public:
    explicit WorldPictures(const Artwork& art)
        : ground{&art.at("world.yard"), &art.at("world.house")},
          banks{&art.at("world.surface.black"), &art.at("world.surface.red"), &art.at("world.surface.player"),
                &art.at("world.nest.black"), &art.at("world.nest.red"), &art.at("world.nest.player")},
          walking(art.at("actor.spider.body")), dying(art.at("actor.spider.dying")) {}

    const Frames& terrain(bool house) const { return *ground[house]; }
    const ArtFrame& life(Plane plane, const Occupant& a) const {
        auto bank = (plane == Plane::surface ? 0 : 3) + (a.controlled ? 2 : a.colony == Side::red ? 1 : 0);
        return banks[bank]->at(life_slot(a));
    }
    const ArtFrame& spider(bool dead, unsigned direction, unsigned phase) const {
        return dead ? dying.at(phase) : walking.at(direction);
    }

  private:
    const Frames *ground[2], *banks[6];
    const Frames &walking, &dying;
};

// Yard motion phases are snapshots, so walking indexes the three distinct poses.
inline const ArtFrame& yard_pose(const Artwork& art, Species kind, int phase) {
    constexpr const char* heading[] = {"north", "east", "south", "west"};
    auto pose = [&](std::string_view name, int first) -> const ArtFrame& {
        return art.at(name).at(static_cast<unsigned>(phase - first));
    };
    auto walk = [&](const std::string& name, int first) -> const ArtFrame& {
        int row = (phase - first) / 3;
        return pose(name + heading[row], first + 3 * row);
    };
    switch (kind) {
    case Species::cat:
        if (phase >= 0 && phase < 3) return pose("actor.yard.cat.east", 0);
        if (phase >= 3 && phase < 6) return pose("actor.yard.cat.west", 3);
        if (phase >= 10 && phase < 13) return pose("actor.yard.cat.sit", 10);
        if (phase >= 20 && phase < 30) return pose("actor.yard.cat.jump", 20);
        break;
    case Species::dog:
        if (phase >= 0 && phase < 12) return walk("actor.yard.dog.run.", 0);
        if (phase >= 100 && phase < 102) return pose("actor.yard.dog.wag", 100);
        if (phase >= 102 && phase < 104) return pose("actor.yard.dog.stretch", 102);
        break;
    case Species::human:
        if (phase >= 0 && phase < 12) return walk("actor.yard.human.walk.", 0);
        if (phase >= 20 && phase < 24) return pose("actor.yard.human.stand", 20);
        if (phase >= 100 && phase < 112) return walk("actor.yard.human.mow.", 100);
        if (phase >= 200 && phase < 202) return pose("actor.house.human", 200);
        if (phase >= 900 && phase < 904) return pose("actor.house.door", 900);
        break;
    default: break;
    }
    throw std::logic_error("Unknown yard pose " + std::to_string(int(kind)) + "/" + std::to_string(phase));
}

} // namespace simant::resources
