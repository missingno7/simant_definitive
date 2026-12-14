#include "strings.hpp"
#include <stdexcept>
#include <string>

namespace trial {
using namespace simant;

namespace {
struct Text { std::string_view normal, extended; };

template<auto Last, std::size_t N>
std::string_view lookup(const Text (&table)[N], decltype(Last) key, bool extended) {
    static_assert(N == static_cast<unsigned>(Last)+1);
    const auto index = static_cast<unsigned>(key);
    if (index >= N || table[index].normal.empty())
        throw std::invalid_argument("Missing trial string for key " + std::to_string(index));
    return extended ? table[index].extended : table[index].normal;
}
}

int value(const HistoryPoint& point, Series key) {
    constexpr int HistoryPoint::* fields[]{
        &HistoryPoint::black_population, &HistoryPoint::red_population,
        &HistoryPoint::black_food, &HistoryPoint::red_food, &HistoryPoint::black_health,
        &HistoryPoint::red_health, &HistoryPoint::surface_food, &HistoryPoint::black_eaten,
        &HistoryPoint::black_expired, &HistoryPoint::black_killed};
    const auto index = static_cast<unsigned>(key);
    if (index >= std::size(fields)) throw std::invalid_argument("Unknown history series");
    return point.*fields[index];
}

std::string_view Strings::operator()(Label key) const {
    static constexpr Text table[]{
        {"SimAnt", "SímAnt Colony"},
        {"World", "Hábitat"},
        {"Inspector", "Ínspection"},
        {"Statistics", "Cólony statistics"},
        {"Overview", "Át a glance"},
        {"History", "Pást trends"},
        {"Series", "Dáta lines"},
        {"Range", "Tíme span"},
        {"All", "Áll time"},
        {"Last 32", "Látest 32"},
        {"Last 16", "Látest 16"},
        {"Step", "Stép no."},
        {"Identity", "Índividual ID"},
        {"Kind", "Spécies"},
        {"Colony", "Hóme colony"},
        {"Caste", "Ánt caste"},
        {"Activity", "Cúrrent task"},
        {"Load", "Cárgo"},
        {"Heading", "Dírection"},
        {"Cell", "Máp cell"},
        {"Plane", "Máp layer"},
        {"Controlled", "Pláyer control"},
        {"Yes", "Trúe"},
        {"No", "Fálse"},
        {"None", "Ábsent"},
        {"Gone", "Ábsent"},
        {"Last seen", "Lást sighting"},
        {"Cause", "Réason"},
        {"Transitions", "Récent changes"},
        {"Commands", "Gíve orders"},
        {"Unpin", "Rélease"},
        {"Select an individual to inspect it", "Chóose a creature in the world to see its details"},
        {"Attack", "Áttack ant"},
        {"Request food", "Ásk for a meal"},
        {"Exchange", "Swáp bodies"},
        {"Target as prey", "Márk as spider prey"},
        {"Same colony", "Yóur own colony"},
        {"All adults", "Áll adult ants"},
        {"Workers", "Wórker ants"},
        {"Soldiers", "Sóldier ants"},
        {"Males", "Mále ants"},
        {"Young queens", "Únmated queens"},
        {"Queens", "Qúeen ants"},
        {"Brood", "Áll brood"},
        {"Eggs", "Égg count"},
        {"Larvae", "Lárval ants"},
        {"Pupae", "Púpal ants"},
        {"Food", "Stóres"},
        {"Health", "Cóndition"},
        {"Expand", "Shów more"},
        {"Collapse", "Shów less"},
        {"Zoom in", "Mágnify"},
        {"Zoom out", "Réduce view"},
        {"Reset", "Réstore"},
        {"Follow", "Tráck ant"},
        {"Paused", "Ón hold"},
        {"Attack this individual", "Órder an attack on this creature"},
        {"Ask this ant for food", "Ásk this ant to share a meal"},
        {"Take control of this body", "Swítch to controlling this creature"},
        {"Send the spider after this prey", "Téll the spider to hunt this chosen prey"},
    };
    return lookup<Label::prey_tip>(table, key, long_text);
}

std::string_view Strings::operator()(Series key) const {
    static constexpr Text table[]{
        {"Black population", "Bláck ant population"},
        {"Red population", "Réd ant population"},
        {"Black food", "Bláck food stores"},
        {"Red food", "Réd food stores"},
        {"Black health", "Bláck colony health"},
        {"Red health", "Réd colony health"},
        {"Surface food", "Fóod on the surface"},
        {"Black ants eaten", "Bláck ants consumed"},
        {"Black ants expired", "Bláck ants that expired"},
        {"Black ants killed", "Bláck ants lost to kills"},
    };
    return lookup<Series::black_killed>(table, key, long_text);
}

std::string_view Strings::operator()(Side key) const {
    static constexpr Text table[]{
        {"Black", "Bláck ants"},
        {"Red", "Réd ants"},
    };
    return lookup<Side::red>(table, key, long_text);
}

std::string_view Strings::operator()(Species key) const {
    static constexpr Text table[]{
        {"Ant", "Án ant"},
        {"Spider", "Á spider"},
        {"Cat", "Thé cat"},
        {"Dog", "Thé dog"},
        {"Human", "Á human"},
        {"Bird", "Á bird"},
        {}, // reserved
        {}, // reserved
        {}, // reserved
        {}, // reserved
        {"Antlion", "Án antlion"},
        {"Sowbug", "Á sowbug"},
        {"Caterpillar", "Á caterpillar"},
    };
    return lookup<Species::caterpillar>(table, key, long_text);
}

std::string_view Strings::operator()(Caste key) const {
    static constexpr Text table[]{
        {"None", "Nó caste"},
        {"Brood", "Ímmature"},
        {"Worker", "Á worker"},
        {"Soldier", "Á soldier"},
        {"Male", "Mále ant"},
        {"Young queen", "Án unmated queen"},
        {"Queen", "Thé queen"},
        {"Replete", "Fóod replete"},
        {"In combat", "Ín a fight"},
        {"Unknown", "Únclassified"},
    };
    return lookup<Caste::unknown>(table, key, long_text);
}

std::string_view Strings::operator()(Activity key) const {
    static constexpr Text table[]{
        {"Roaming", "Wándering"},
        {"Nesting", "Nést work"},
        {"Foraging", "Séeking food"},
        {"Returning food", "Táking food home"},
        {"Digging in", "Dígging inward"},
        {"Digging out", "Dígging outward"},
        {"Recruited", "Ón recruitment"},
        {"Attacking", "Máking an attack"},
        {"Developing", "Ín development"},
        {"Queen", "Qúeen duties"},
        {"Fighting", "Ín combat"},
        {"Alarm", "Ón alert"},
        {"Defending", "Ón defense"},
        {"Resting", "Táking a rest"},
        {"Preparing flight", "Préparing for flight"},
        {"Leaving", "Départing"},
        {"Flying", "Ín flight"},
        {"Drowning", "Góing under"},
        {"Unnamed", "Únspecified"},
        {"Red initiator", "Réd colony initiator"},
        {"Idle", "Át rest"},
        {"Walking", "Ón the move"},
        {"Interacting", "Ín interaction"},
        {"Digging", "Éxcavating"},
        {"Requesting food", "Ásking for a meal"},
        {"Pursuing", "Gíving chase"},
        {"Feeding", "Háving a meal"},
        {"Dying", "Néar death"},
        {"Waiting", "Stánding by"},
        {"Emerging", "Cóming out"},
        {"Retracting", "Dráwing back"},
        {"Sitting", "Sítting still"},
        {"Fleeing", "Éscaping"},
        {"Mowing", "Cútting grass"},
        {"Dormant", "Ín dormancy"},
    };
    return lookup<Activity::dormant>(table, key, long_text);
}

std::string_view Strings::operator()(Load key) const {
    static constexpr Text table[]{
        {"None", "Nóthing"},
        {"Egg", "Án egg"},
        {"Food", "Á meal"},
        {"Dirt", "Á clod"},
        {"Pebble", "Á pebble"},
    };
    return lookup<Load::pebble>(table, key, long_text);
}

std::string_view Strings::operator()(Heading key) const {
    static constexpr Text table[]{
        {"North", "Tó north"},
        {"Northeast", "Tó northeast"},
        {"East", "Tó east"},
        {"Southeast", "Tó southeast"},
        {"South", "Tó south"},
        {"Southwest", "Tó southwest"},
        {"West", "Tó west"},
        {"Northwest", "Tó northwest"},
    };
    return lookup<Heading::north_west>(table, key, long_text);
}

std::string_view Strings::operator()(Plane key) const {
    static constexpr Text table[]{
        {"Yard", "Thé yard"},
        {"Surface", "Ábove ground"},
        {"Black nest", "Bláck ant nest"},
        {"Red nest", "Réd ant nest"},
    };
    return lookup<Plane::red_nest>(table, key, long_text);
}

std::string_view Strings::operator()(Change key) const {
    static constexpr Text table[]{
        {"Created", "Áppeared"},
        {"Removed", "Dísappeared"},
        {"Moved", "Wálked"},
        {"Relocated", "Répositioned"},
        {"Changed plane", "Swítched map layer"},
        {"Changed form", "Chánged appearance"},
        {"Turned", "Réoriented"},
        {"Changed activity", "Swítched activities"},
        {"Took control", "Ássumed control"},
        {"Released control", "Rélinquished control"},
        {"Regenerated", "Rébuilt the world"},
    };
    return lookup<Change::regenerated>(table, key, long_text);
}

std::string_view Strings::operator()(Cause key) const {
    static constexpr Text table[]{
        {"None", "Nó cause"},
        {"Generation", "Wórld creation"},
        {"Load", "Lóading"},
        {"Placement", "Pláced here"},
        {"Birth", "Néw birth"},
        {"Development", "Grówth stage"},
        {"Death", "Lóss of life"},
        {"Combat", "Ín combat"},
        {"Predation", "Prédator attack"},
        {"Starvation", "Láck of food"},
        {"Drowning", "Únder water"},
        {"Flight", "Ín flight"},
        {"Aggregation", "Mérged into group"},
        {"Capacity", "Spáce limit"},
        {"Overwrite", "Óverwritten"},
        {"Custody", "Ín custody"},
        {"Exchange", "Bódy exchange"},
        {"Replacement", "Réplaced body"},
        {"Conversion", "Móde conversion"},
        {"Edit", "Éditing"},
        {"Departure", "Léft the area"},
        {"Impact", "Án impact"},
        {"Arrival", "Árrived here"},
        {"Stale record", "Óutdated record"},
    };
    return lookup<Cause::stale_record>(table, key, long_text);
}

std::string_view Strings::operator()(DeathCause key) const {
    static constexpr Text table[]{
        {"Combat", "Ín combat"},
        {"Spider", "Spíder attack"},
        {"Antlion", "Ántlion attack"},
        {"Spider overwhelmed", "Spíder was overwhelmed"},
        {"Spider left patch", "Spíder left the area"},
        {"Trampled", "Crúshed by foot"},
        {"Mower", "Láwn mower"},
        {"Drowning", "Únder water"},
        {"Starvation", "Láck of food"},
        {"Insecticide", "Ínsecticide spray"},
        {"Electrocution", "Électrical shock"},
    };
    return lookup<DeathCause::electrocution>(table, key, long_text);
}

std::string_view Strings::operator()(Admission key) const {
    static constexpr Text table[]{
        {"Available", "Réady to use"},
        {"Invalid parameter", "Ínvalid order parameter"},
        {"Outside the world", "Béyond the world boundary"},
        {"Wrong plane", "Wróng map layer"},
        {"Game over", "Gáme has ended"},
        {"Decision pending", "Áwaiting a decision"},
        {"Stale decision", "Décision has expired"},
        {"Wrong decision", "Wróng type of decision"},
        {"No player body", "Nó controlled body"},
        {"Requires an ant", "Cóntrol an ant first"},
        {"Requires the spider", "Cóntrol the spider first"},
        {"Requires a founder", "Néeds a founding queen"},
        {"Surface only", "Ónly on the surface"},
        {"Go deeper in nest", "Gó deeper in the nest"},
        {"Selecting a target", "Tárget selection active"},
        {"Already here", "Álready at destination"},
        {"No order", "Nó active order"},
        {"Wrong action", "Áction does not apply"},
        {"Already carrying", "Álready carrying a load"},
        {"Empty-handed", "Cárrying nothing"},
        {"Target missing", "Tárget no longer here"},
        {"Ineligible target", "Tárget is ineligible"},
        {"No space", "Nót enough room"},
        {"Full game only", "Réquires a full game"},
        {"Colony too small", "Cólony is too small"},
        {"No black colony", "Nó black colony here"},
        {"No reproductives", "Nó reproductive ants"},
        {"No queens", "Nó queens available"},
        {"Out of range", "Béyond reach"},
        {"Wrong lesson", "Dífferent lesson"},
        {"Quick game only", "Réquires a quick game"},
        {"Experiment only", "Réquires experiment mode"},
    };
    return lookup<Admission::requires_experiment>(table, key, long_text);
}

} // namespace trial
