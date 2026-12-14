#pragma once

#include <simant/artwork.hpp>
#include <simant/engine.hpp>

namespace simant::resources {

// recon: DoCalcTile (src/ui/edit_view.c), ANT_CASTE_* (include/ant_ids.h)
// Occupancy wins over the individual list, even for an orphaned mark.
// Cargo is part of the pose. A carried stone uses the dirt row.
inline unsigned body_row(const Occupant& a) {
    if (a.mark == AntMark::unnamed_a) return 11;
    if (a.mark == AntMark::unnamed_b) return 15;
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

inline unsigned life_row(const Occupant& a) {
    const bool residual = a.controlled && a.part == Segment::tail && a.caste != Caste::queen;
    return body_row(a) + unsigned(residual);
}

inline unsigned life_slot(const Occupant& a) {
    if (a.caste == Caste::brood && a.part != Segment::tail) return static_cast<unsigned>(a.brood_phase.value_or(0));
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

    // recon: DoCalcTile (src/ui/edit_view.c), unsigned byte wrap underground.
    const ArtFrame& terrain(bool house, const CellInfo& cell) const {
        const auto bias = cell.at.plane == Plane::surface ? 0 : 0x70;
        return ground[house]->at(static_cast<Byte>(cell.terrain_variant - bias));
    }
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

// recon: SimKidInside, SimKidOutside, SimCat, SimDog, SimBird (src/simulation/yard.c).
inline const ArtFrame& yard_pose(const Artwork& art, Species kind, const YardPose& p) {
    using F = YardPose::Family;
    auto pose = [&](std::string_view name) -> const ArtFrame& {
        return art.at(name).at(static_cast<unsigned>(p.phase));
    };
    auto direction = [&] {
        switch (p.facing.value()) {
        case Heading::north: return "north";
        case Heading::east: return "east";
        case Heading::south: return "south";
        case Heading::west: return "west";
        default: throw std::logic_error("Expected cardinal Yard heading");
        }
    };
    switch (kind) {
    case Species::cat:
        if (p.family == F::walking) return pose(std::string("actor.yard.cat.") + direction());
        if (p.family == F::sitting) return pose("actor.yard.cat.sit");
        if (p.family == F::jumping) return pose("actor.yard.cat.jump");
        break;
    case Species::dog:
        if (p.family == F::running) return pose(std::string("actor.yard.dog.run.") + direction());
        if (p.family == F::wagging) return pose("actor.yard.dog.wag");
        if (p.family == F::stretching) return pose("actor.yard.dog.stretch");
        break;
    case Species::human:
        if (p.family == F::walking) return pose(std::string("actor.yard.human.walk.") + direction());
        if (p.family == F::standing) return art.at("actor.yard.human.stand").at(unsigned(p.facing.value()) / 2);
        if (p.family == F::mowing) return pose(std::string("actor.yard.human.mow.") + direction());
        if (p.family == F::indoors) return pose("actor.house.human");
        if (p.family == F::door) return pose("actor.house.door");
        break;
    case Species::bird:
        if (p.family == F::flying) return pose("actor.yard.bird");
        break;
    default: break;
    }
    throw std::logic_error("Unknown yard pose " + std::to_string(int(kind)) + "/" + std::to_string(int(p.family)));
}

} // namespace simant::resources
