#include "gt4r/app/mod_store.h"

#include "gt4r/app/app.h"
#include "gt4r/save/host_files.h"

#include "base/config.h"
#include "vfs/vfs.h"

#include <algorithm>

namespace gt4r {

ModStore& mod_store() {
    static ModStore m;
    return m;
}

bool ModStore::checks(App& app) { return gt3r::to_lower(app.config().get("store", "update_check").value_or("on")) != "off"; }
void ModStore::set_checks(App& app, bool on) {
    app.config().set("store", "update_check", on ? "on" : "off");
    app.save_config();
}

store::Store& ModStore::store(App& app) {
    if (!store_) store_ = std::make_unique<store::Store>(app.data_dir(), app.mods_dir());
    return *store_;
}

void ModStore::startup(App& app, bool network) {
    if (!network || !checks(app) || !app.vfs()) return;
    const std::vector<store::Installed>& in = installed(app);
    if (std::any_of(in.begin(), in.end(), [](const store::Installed& i) { return bool(i.record); })) store(app).open_saved(true);
}

void ModStore::poll(App& app) {
    const bool may = std::exchange(may_install_, false);
    if (!store_) return;
    if (may)
        for (const store::Job& j : store_->jobs())
            if (j.stage == store::Job::Stage::Ready) app.course_ahead().forget(); // (it may be reading the mod that is replaced)
    store_->poll(may);
    if (store_->take_installed() && app.vfs()) app.rescan_mods();
}

void ModStore::shutdown() { store_.reset(); }

const std::vector<store::Installed>& ModStore::installed(App& app) {
    if (!app.vfs()) return installed_.clear(), vfs_ = nullptr, installed_;
    if (vfs_ == app.vfs() && generation_ == app.mods_generation()) return installed_;
    vfs_ = app.vfs(), generation_ = app.mods_generation(), updates_list_ = -1;
    std::vector<store::Folder> folders;
    for (const gt3r::ModInfo& m : app.vfs()->mods()) {
        store::Folder f{m.id, m.name, m.version, m.author, std::nullopt};
        if (const std::optional<std::string> t = host::read_text(m.root + "/" + store::kRecordFile)) f.record = store::read_record(*t);
        folders.push_back(std::move(f));
    }
    return installed_ = store::installed_mods(folders);
}

const store::Installed* ModStore::installed(App& app, const std::string& slug) {
    for (const store::Installed& i : installed(app))
        if (i.record && i.record->slug == slug) return &i;
    return nullptr;
}

const store::Mod* ModStore::update(App& app, const store::Installed& mod) {
    const store::Mod* site = mod.record ? store(app).find(mod.record->slug) : nullptr;
    return site && store::is_update(*site, *mod.record) ? site : nullptr;
}

int ModStore::updates(App& app) {
    if (!store_) return 0;
    const std::vector<store::Installed>& in = installed(app);
    if (updates_list_ != store_->list_serial()) {
        updates_list_ = store_->list_serial();
        updates_ = int(std::count_if(in.begin(), in.end(), [&](const store::Installed& i) { return update(app, i) != nullptr; }));
    }
    return updates_;
}

std::string ModStore::note(App& app) {
    if (!store_) return {};
    for (const store::Job& j : store_->jobs()) {
        if (j.stage == store::Job::Stage::Asking) return "A question";
        if (j.stage == store::Job::Stage::Downloading && j.total()) return "Downloading " + std::to_string(j.done() * 100 / j.total()) + "%";
        if (!j.ended() && j.stage != store::Job::Stage::Waiting) return "Installing";
    }
    const int n = updates(app);
    return !n ? std::string() : std::to_string(n) + (n == 1 ? " update" : " updates");
}

} // namespace gt4r
