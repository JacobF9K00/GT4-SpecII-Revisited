#pragma once

// Which mod of the site a mods folder came from: a small file the store leaves in each folder it installs. A folder without one was
// installed by hand, and the store says so instead of guessing its version by its name. The file goes with the folder: a mod
// removed, or replaced by hand (its whole folder), has none left.

#include "gt4r/store/catalog.h"

#include <optional>
#include <string>
#include <vector>

namespace gt4r::store {

inline constexpr const char* kRecordFile = ".gtmods-store.json";

struct Record {
    s64 id = 0; // the site's version
    std::string slug, name, version, sha256;
    std::string own_version; // the folder's mod.ini's when it was installed
};
std::string write_record(const Record& r);
std::optional<Record> read_record(std::string_view json); // nullopt: none of ours

// A folder of mods/, as the game's mod scan has it.
struct Folder {
    std::string id, name, version, author;
    std::optional<Record> record;
};
// What the Installed page lists: a mod of the site with its folders, or one folder installed by hand.
struct Installed {
    std::vector<std::string> folders;
    std::string name, version, author;
    std::optional<Record> record; // nullopt: by hand, or changed by hand since (its mod.ini has another version now)
};
std::vector<Installed> installed_mods(const std::vector<Folder>& folders);

// Whether the site's version of a mod is an update of the installed one: uploaded later, another file, and not named as an older
// version.
bool is_update(const Mod& site, const Record& installed);

} // namespace gt4r::store
