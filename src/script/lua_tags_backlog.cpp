// lua_tags_backlog.cpp — [backloglayer] / [writebacklog] and the engine's
// paged backlog model.
//
// Original: the backlog model lives in the engine context (ctx+0xc0, created
// with the context). The [backloglayer] handler (0x1400d21b0) only configures
// and queries it; pages are appended by the `rp` page boundary
// (0x1400ccd40 → 0x14011e3c0, gated by ctx+0x37f0 `write` and carrying
// ctx+0x37f1 `includefont`). `bind` registers an engine view object for the
// layer named by `id` (0x1400d2633-0x1400d276a, layer manager vtable+0x168);
// this port's backlog UI is the framework's own Lua view, so binding records
// the association and exposes the same model to scripts/hosts.
#include "script/lua_engine.h"
#include "log/logger.h"

#include <cstdlib>
#include <string>

namespace artc {

namespace {
// A flag attribute uses the original's "single byte '0' means false" rule
// (0x140367690); a value with any other length is true. An empty value is the
// same as "attribute absent" for write/includefont/bind (0x1400d2322 etc.):
// the field keeps its previous value.
bool FlagValue(const std::map<std::string, std::string> &m, const char *name,
               bool *out) {
    const auto it = m.find(name);
    if (it == m.end() || it->second.empty()) return false;
    *out = !(it->second.size() == 1 && it->second[0] == '0');
    return true;
}
} // namespace

bool LuaEngine::BacklogFlag(const std::string &value) {
    return !(value.size() == 1 && value[0] == '0');
}

// [rp] is the message-page boundary. The original records the finished page in
// the backlog model before clearing the message layer (0x1400ccd40: it reads
// ctx+0x37f0/ctx+0x37f1 and calls 0x14011e3c0 with ctx+0xc0).
void LuaEngine::AppendBacklogPage() {
    if (!backlog_write_ || msg_layer_.empty()) return;
    const auto it = msg_text_.find(msg_layer_);
    if (it == msg_text_.end() || it->second.text.empty()) return;
    BacklogPage page;
    page.text = it->second.text;
    page.layer = msg_layer_;
    if (backlog_include_font_) {
        // Same style resolution the visible page used: fontdefault first,
        // then the slot's own font stack attributes (see TagPrint).
        page.font = font_defaults_;
        const auto fo = font_of_.find(msg_layer_);
        if (fo != font_of_.end())
            for (const auto &kv : fo->second) page.font[kv.first] = kv.second;
    }
    backlog_pages_.push_back(std::move(page));
    Log(kLogInfo, "backlog: page " + std::to_string(backlog_pages_.size()) +
                      " recorded (" + std::to_string(backlog_pages_.back().text.size()) +
                      " bytes)");
}

// [writebacklog mode=…] — the original handler 0x1400d30a0 has exactly one
// attribute (`mode`) and writes the same ctx+0x37f0 byte as
// [backloglayer write=…]; the "single '0' means false" rule is shared.
bool LuaEngine::TagWriteBacklog(const std::string &tag, TagAttrs &m) {
    const auto it = m.find("mode");
    if (it != m.end() && !it->second.empty())
        backlog_write_ = BacklogFlag(it->second);
    return true;
}

// [backloglayer] — 15 attributes, processed in the original's fixed order
// (id, write, includefont, bind, clear, get_page_size,
//  get_displayed_page_min, get_displayed_page_max, get_scroll_max, page
//  [get_page_annotation / get_page_offset], set_margin_top/middle/bottom).
// Query attributes publish system variables whose *key is the attribute name*
// (ctx+0xb0 vtable+0x20/+0x28, the same channel as s.status.commandskip).
bool LuaEngine::TagBacklogLayer(const std::string &tag, TagAttrs &m) {
    // id -> backlog layer name (ctx+0x37d0).
    if (const auto id = m.find("id"); id != m.end() && !id->second.empty())
        backlog_layer_id_ = id->second;

    // write / includefont -> ctx+0x37f0 / ctx+0x37f1.
    bool flag = false;
    if (FlagValue(m, "write", &flag)) backlog_write_ = flag;
    if (FlagValue(m, "includefont", &flag)) backlog_include_font_ = flag;

    // bind: reset the displayed window to -1/-1 and the scroll to 0, then
    // register/unregister the engine view for backlog_layer_id_
    // (0x1400d2655/0x1400d2660; unbind 0x1400d27a5-0x1400d27dc).
    if (FlagValue(m, "bind", &flag)) {
        if (flag) {
            backlog_bound_ = true;
            backlog_displayed_min_ = -1;
            backlog_displayed_max_ = -1;
            backlog_scroll_max_ = 0;
        } else {
            backlog_bound_ = false;
        }
    }

    // clear: only while the view has no displayed page (displayed min == -1,
    // 0x1400d283d), then drop the page containers.
    if (m.count("clear") && backlog_displayed_min_ == -1)
        backlog_pages_.clear();

    // Queries publish the model fields under the attribute name.
    if (m.count("get_page_size"))
        sysvals_["get_page_size"] = std::to_string(backlog_pages_.size());
    if (m.count("get_displayed_page_min"))
        sysvals_["get_displayed_page_min"] = std::to_string(backlog_displayed_min_);
    if (m.count("get_displayed_page_max"))
        sysvals_["get_displayed_page_max"] = std::to_string(backlog_displayed_max_);
    if (m.count("get_scroll_max"))
        sysvals_["get_scroll_max"] = std::to_string(backlog_scroll_max_);

    // page: validate the index against the page count (0x1400d2c56); only a
    // valid index runs the get_page_annotation/get_page_offset sub-commands.
    if (const auto page_it = m.find("page"); page_it != m.end()) {
        const int index = std::atoi(page_it->second.c_str());
        if (index >= 0 && static_cast<size_t>(index) < backlog_pages_.size()) {
            const BacklogPage &page = backlog_pages_[static_cast<size_t>(index)];
            if (m.count("get_page_annotation"))
                sysvals_["get_page_annotation"] = page.annotation;
            if (m.count("get_page_offset"))
                sysvals_["get_page_offset"] =
                    std::to_string(static_cast<int>(page.offset));  // cvttss2si
        }
    }

    // Margins are floats (strtod, 0x1402602d4) at ctx+0xc0 +0x398/+0x39c/+0x3a0.
    auto margin = [&](const char *name, int slot) {
        const auto it = m.find(name);
        if (it == m.end() || it->second.empty()) return;
        backlog_margin_[slot] =
            static_cast<float>(std::strtod(it->second.c_str(), nullptr));
    };
    margin("set_margin_top", 0);
    margin("set_margin_middle", 1);
    margin("set_margin_bottom", 2);
    return true;
}

} // namespace artc
