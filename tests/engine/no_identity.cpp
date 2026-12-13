// Test-only link replacement for identity.cpp. No tracking writes or lookups.
#include "simant/identity.hpp"

namespace simant::identity {
i16 plane(const Simulation&, const Nest&) { return {}; }
void begin(Simulation&) {}
void import_world(Simulation&) {}
void reset(Simulation&, i16, i16, Cause) {}
void regenerate(Simulation&, i16, i16) {}
void seed(Simulation&, i16, i16, Cause) {}
void overwrite(Simulation&, i16, i16, i16) {}
void overwrite(Simulation&, const u8&) {}
void replacement(Simulation&) {}
void bind_seed(Simulation&, i16, Cause) {}
void transfer_tile(Simulation&, i16, i16, i16) {}
void refresh(Simulation&, i16, i16, Cause) {}
void append(Simulation&, i16, i16, Cause) {}
void shift(Simulation&, i16, i16, i16) {}
void truncate(Simulation&, i16, i16) {}
void remove(Simulation&, i16, i16, Cause) {}
void link(Simulation&, i16, i16, i16) {}
Tag take(Simulation&, i16, i16) { return {}; }
void retire(Simulation&, Tag&, Cause) {}
void prepare(Simulation&, Tag, Cause) {}
void cancel(Simulation&, Cause) {}
void fight(Simulation&, i16, i16, i16, bool, bool) {}
void pickup(Simulation&, i16, i16, i16, i16) {}
void drop(Simulation&, i16, i16) {}
void discard(Simulation&, i16, i16) {}
void released_queen(Simulation&) {}
void clear_surface(Simulation&) {}
void outgoing(Simulation&) {}
void control(Simulation&, Tag, Cause) {}
void keep_load(Simulation&) {}
Tag found(Simulation&, i16, i16, i16) { return {}; }
std::vector<Individual> individuals(const Simulation&) { return {}; }
std::vector<Transition> drain(Simulation&) { return {}; }
}  // namespace simant::identity
