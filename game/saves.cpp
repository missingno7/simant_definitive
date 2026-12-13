#include "play.hpp"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <utility>

namespace play {
using namespace simant;
namespace fs=std::filesystem;
namespace {
fs::path metadata(fs::path file) { file+=".meta"; return file; }

std::string display(const fs::path& path) {
    const auto text=path.u8string();
    return {text.begin(),text.end()};
}

SaveBytes bytes(const fs::path& file) {
    std::ifstream in(file,std::ios::binary);
    if (!in) throw Fault("Cannot open "+display(file));
    SaveBytes result;
    std::array<char,4096> chunk;
    while (in.read(chunk.data(),chunk.size()) || in.gcount())
        result.insert(result.end(),chunk.data(),chunk.data()+in.gcount());
    if (!in.eof()) throw Fault("Cannot read "+display(file));
    return result;
}

std::uint64_t fingerprint(const SaveBytes& data) {
    std::uint64_t value=14695981039346656037ull;
    for (auto byte:data) value=(value^byte)*1099511628211ull;
    return value;
}

std::string timestamp(const fs::path& file) {
    // The MSVC file clock converts via UTC. GCC 12 provides only to_sys.
#if defined(_MSC_VER)
    const auto time=std::chrono::clock_cast<std::chrono::system_clock>(fs::last_write_time(file));
#else
    const auto time=std::chrono::file_clock::to_sys(fs::last_write_time(file));
#endif
    std::ostringstream result;
    const auto day=std::chrono::floor<std::chrono::days>(time);
    const auto date=std::chrono::year_month_day(day);
    const auto clock=std::chrono::hh_mm_ss(std::chrono::floor<std::chrono::minutes>(time-day));
    result << std::setfill('0') << int(date.year()) << '-' << std::setw(2) << unsigned(date.month())
           << '-' << std::setw(2) << unsigned(date.day()) << "  " << std::setw(2) << clock.hours().count()
           << ':' << std::setw(2) << clock.minutes().count() << " UTC";
    return result.str();
}

SaveEntry describe(const fs::path& file) {
    SaveEntry entry{file,display(file.stem()),"Original .ANT file","",timestamp(file)};
    const auto path=metadata(file);
    if (!fs::exists(path)) return entry;
    std::ifstream in(path,std::ios::binary);
    std::string tag,name,summary,score;
    std::uint64_t hash{};
    Image thumb(96,64);
    if (!(in>>tag>>hash) || tag!="SimAnt-1" || in.get()!='\n' ||
        !std::getline(in,name) || !std::getline(in,summary) || !std::getline(in,score) ||
        !in.read(reinterpret_cast<char*>(thumb.pixels.data()),96*64*4)) {
        entry.description="Unreadable metadata for "+display(file.filename());
        return entry;
    }
    if (fingerprint(bytes(file))!=hash) {
        entry.description="Metadata does not match "+display(file.filename());
        return entry;
    }
    entry.name=name;
    entry.description=summary;
    entry.score=score;
    entry.thumbnail=std::move(thumb);
    return entry;
}
} // namespace

void Archive::refresh() {
    entries.clear();
    if (directory.empty() || !fs::exists(directory)) return;
    std::vector<std::pair<fs::file_time_type,fs::path>> files;
    for (const auto& file:fs::directory_iterator(directory)) {
        if (!file.is_regular_file()) continue;
        auto ext=display(file.path().extension());
        for (auto& ch:ext) if (ch>='a' && ch<='z') ch=static_cast<char>(ch-'a'+'A');
        if (ext==".ANT") files.emplace_back(file.last_write_time(),file.path());
    }
    std::ranges::sort(files,std::greater<>{});
    for (const auto& file:files) entries.push_back(describe(file.second));
}

SaveBytes Archive::read(int index) const {
    return bytes(entries.at(static_cast<std::size_t>(index)).file);
}

void Archive::store(SaveEntry entry,const SaveBytes& data) {
    if (directory.empty()) throw Fault("No save directory configured");
    fs::create_directories(directory);
    if (entry.file.empty()) {
        for (std::size_t i=entries.size()+1;;++i) {
            entry.file=directory/("colony-"+std::to_string(i)+".ANT");
            if (!fs::exists(entry.file) && !fs::exists(metadata(entry.file))) break;
        }
    }
    // Complete both writes before replacing a previous save. A mismatched
    // sidecar is reported and never supplies a thumbnail for another game.
    const auto meta=metadata(entry.file);
    auto pending=entry.file, sidecar=meta;
    pending+=".pending";
    sidecar+=".pending";
    if (fs::exists(pending) || fs::exists(sidecar))
        throw Fault("Unfinished save beside "+display(entry.file.filename()));
    try {
        std::ofstream file(pending,std::ios::binary), info(sidecar,std::ios::binary);
        file.write(reinterpret_cast<const char*>(data.data()),static_cast<std::streamsize>(data.size()));
        info<<"SimAnt-1 "<<fingerprint(data)<<'\n'<<entry.name<<'\n'<<entry.description<<'\n'<<entry.score<<'\n';
        info.write(reinterpret_cast<const char*>(entry.thumbnail.value().pixels.data()),96*64*4);
        file.close();
        info.close();
        if (!file || !info) throw Fault("Cannot write "+display(entry.file));
        fs::rename(sidecar,meta);
        fs::rename(pending,entry.file);
    } catch (...) {
        std::error_code error;
        fs::remove(pending,error);
        fs::remove(sidecar,error);
        throw;
    }
    refresh();
}

void Session::save_as(std::string name,int index) {
    SaveEntry entry;
    if (index>=0) {
        const auto& original=archive.entries.at(static_cast<std::size_t>(index));
        entry.file=original.file;
        name=original.name;
    }
    if (name.find_first_not_of(' ')==name.npos || name.find_first_of("\r\n")!=name.npos)
        throw Fault("Enter a name for your save");
    entry.name=std::move(name);
    const auto& g=game();
    const auto state=progress(g);
    entry.description=state.name.text+"    Black "+std::to_string(colony_status(g,Side::black).adults.raw())+
                      "   Red "+std::to_string(colony_status(g,Side::red).adults.raw());
    const auto rating=standing(g);
    entry.score=rating.show_score ? rating.rating.text+"    "+std::to_string(rating.score.total.raw()) : "No score";
    auto& thumb=entry.thumbnail.emplace(96,64);
    const auto player=player_status(g);
    const auto v=logical_view(g);
    const bool controlled=player.control!=PlayerStatus::Control::experimental;
    const auto plane=controlled ? player.plane : v.plane;
    const int x=std::clamp((controlled ? player.x.raw() : v.origin[0].raw()+v.columns.raw()/2)-3,0,plane==1 ? 122 : 58);
    const int y=std::clamp((controlled ? player.y.raw() : v.origin[1].raw()+v.rows.raw()/2)-2,0,60);
    auto scene=scene::untinted_world(g,plane,{i16::wrap(x),i16::wrap(y),6,4});
    std::erase_if(scene,[](const scene::Entry& e){ return e.layer==scene::Layer::ribbon; });
    art.renderer.draw(thumb.canvas(),scene,{render::Space::edit,-x*16,-y*16});

    SaveBytes buffer;
    Command cmd{K::save};
    cmd.buffer=&buffer;
    cmd.file_select=true;
    auto next=std::make_unique<Game>(g);
    submit(*next,cmd);
    archive.store(std::move(entry),buffer);
    *storage=std::move(*next);
    planes={};
}

void Session::replace_game(int index,bool load_file,bool answered) {
    // LoadGame can modify its recipient before detecting a short file.
    // Keep the live game and its notifications intact on failure.
    auto next=std::make_unique<Game>(game());
    auto old_log=std::move(log);
    log.clear();
    auto old_advice=std::exchange(advice,std::nullopt);
    try {
        Command cmd{K::new_game,i16::wrap(index)};
        SaveBytes buffer;
        if (load_file) {
            buffer=archive.read(index);
            cmd=Command{K::load};
            cmd.file_select=true;
            cmd.prompt_answered=answered;
            cmd.buffer=&buffer;
        }
        cmd.startup=startup;
        submit(*next,cmd);
        if (end_chooser) finish_pass(*next);
        end_chooser=false;
        conclusion.reset();
        bulletin.reset();
        readings.clear();
        startup.reset();
        *storage=std::move(*next);
        planes={};
    } catch (...) {
        log=std::move(old_log);
        advice=std::move(old_advice);
        throw;
    }
}
} // namespace play
