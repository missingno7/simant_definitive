#pragma once

#include "simant/content.hpp"
#include "simant/scene.hpp"
#include "simant/session.hpp"
#include "simant/tutorial.hpp"

namespace simant {

std::optional<InspectionText> last_inspection(const Game&);

struct Progress : GameProgress {
    u32 logical_ticks;
};
Progress progress(const Game&);

struct PlayerStatus : PlayerState {
    // Target-free actions. See cell_actions for goals.
    std::vector<Command> actions;
};
PlayerStatus player_status(const Game&);

// Current pointer actions with the exact command to submit. Eating uses the
// pickup gesture, and entering a nest uses a walk. These are attempts based
// on the current cell. Movement, hunger and occupancy can change en route.
struct CellAction {
    CellVerb verb;
    Command command;
};
std::vector<CellAction> cell_actions(const Game&, i16 plane, i16 x, i16 y);

// Also preview cells a larger physical camera can see before a logical scroll.
std::vector<CellAction> cell_actions(const Game&, i16 plane, i16 x, i16 y, TargetView);

struct ArticleLink {
    Command command;
    std::string label;
    std::optional<Text> definition{};
};
struct Information {
    Text title;
    std::vector<Text> paragraphs;
    std::vector<ContentRef> illustrations;
    // Picture links in reading order, then glossary links in the text.
    std::vector<ArticleLink> links;
};
Information information(const Game&, bool introduction = false);
// All cards indexed by link destination, independent of the current logical view.
std::map<i16, Information> information_cards(const Game&);
std::optional<Command> glossary_link(std::string word);

struct Notifications {
    std::optional<Text> local, overview, speech, human;
    i32 local_deadline, overview_deadline;
};
Notifications notifications(const Game&);

}  // namespace simant
