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
#include "render/compositor.h"
#include "log/logger.h"

#include <algorithm>
#include <cstdio>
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
// ctx+0x37f0/ctx+0x37f1 and calls 0x14011e3c0 with ctx+0xc0). `rp` itself may
// override the global write byte once through its `backlog` attribute.
void LuaEngine::AppendBacklogPage(const TagAttrs &rp_attrs) {
    bool write = backlog_write_;
    if (const auto it = rp_attrs.find("backlog"); it != rp_attrs.end())
        write = BacklogFlag(it->second);
    if (!write || msg_layer_.empty()) return;
    const auto it = msg_text_.find(msg_layer_);
    // The original needs a "print" tag record on this page (0x14011e49c);
    // for us "the message layer has accumulated text" is the same condition.
    if (it == msg_text_.end() || it->second.text.empty()) return;
    // Stable maximum: while more than 100 pages exist, evict the oldest before
    // appending (0x14011e50d compares 0x64 and pops all three rings).
    while (backlog_pages_.size() > 100) backlog_pages_.erase(backlog_pages_.begin());
    BacklogPage page;
    // Page rect: the original asks the message layer for its text bounds
    // (vtable+0x108 → 4 floats, sorted). Our layer info carries the display
    // rect in stage units.
    if (compositor_) {
        const auto info = compositor_->GetLayerInfo(msg_layer_);
        if (info.found) {
            page.rect[0] = info.left;
            page.rect[1] = info.top;
            page.rect[2] = info.width;
            page.rect[3] = info.height;
        }
    }
    page.text = it->second.text;
    page.layer = msg_layer_;
    // The engine reads the page annotation from the system variable
    // `s.backlog.annotation` at rp time (0x1400cce89-0x1400ccead).
    auto sys = [&](const char *key) -> std::string {
        const auto v = vars_.find(key);
        if (v != vars_.end()) return v->second;
        const auto sv = sysvals_.find(key);
        return sv == sysvals_.end() ? std::string() : sv->second;
    };
    page.annotation = sys("s.backlog.annotation");
    if (page.annotation.empty()) page.annotation = sys("backlog.annotation");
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

    // bind: with no pages the whole bind is a no-op (0x1400d2642 checks
    // model+0x340 != 0); otherwise reset the displayed window to -1/-1 and the
    // scroll to 0, then register/unregister the engine view for
    // backlog_layer_id_ (0x1400d2655/0x1400d2660; unbind 0x1400d27a5).
    if (FlagValue(m, "bind", &flag)) {
        if (flag) {
            if (!backlog_pages_.empty()) {
                backlog_bound_ = true;
                backlog_displayed_min_ = -1;
                backlog_displayed_max_ = -1;
                backlog_scroll_ = 0;
            }
        } else {
            ResetBacklogView();
        }
    }

    // clear: only while the view has no displayed page (displayed min == -1,
    // 0x1400d283d), then drop the page containers.
    if (m.count("clear") && backlog_displayed_min_ == -1) {
        backlog_pages_.clear();
    }

    // Queries publish the model fields under the attribute name.
    if (m.count("get_page_size"))
        sysvals_["get_page_size"] = std::to_string(backlog_pages_.size());
    if (m.count("get_displayed_page_min"))
        sysvals_["get_displayed_page_min"] = std::to_string(backlog_displayed_min_);
    if (m.count("get_displayed_page_max"))
        sysvals_["get_displayed_page_max"] = std::to_string(backlog_displayed_max_);
    if (m.count("get_scroll_max"))
        sysvals_["get_scroll_max"] = std::to_string(static_cast<int>(backlog_scroll_));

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

// [backlog] — viewer configuration (handler 0x1400d4c00). Unlike
// [backloglayer], this tag's `clear` is not gated by the displayed page, and
// `allow` controls whether the viewer may open (ctx+0x37f2, read at the mode-6
// entry). `layer`/`hide` were not fully resolved in the binary; they are
// accepted and logged rather than silently ignored.
bool LuaEngine::TagBacklog(const std::string &tag, TagAttrs &m) {
    bool flag = false;
    if (FlagValue(m, "allow", &flag)) backlog_allow_ = flag;
    if (FlagValue(m, "includefont", &flag)) backlog_include_font_ = flag;
    if (const auto ml = m.find("messagelayer"); ml != m.end() && !ml->second.empty())
        backlog_layer_id_ = ml->second;
    if (m.count("clear")) backlog_pages_.clear();
    if (m.count("layer") || m.count("hide"))
        Log(kLogWarn, "backlog: 'layer'/'hide' attributes are not implemented "
                      "(unresolved in the original handler)");
    return true;
}

// Model-side reset on viewer close (0x14011f400): drop the bound view, clear
// the displayed window and release the renderable pages in that window.
void LuaEngine::ResetBacklogView() {
    backlog_bound_ = false;
    backlog_displayed_min_ = -1;
    backlog_displayed_max_ = -1;
    backlog_scroll_ = 0;
    for (auto &page : backlog_pages_) page.has_renderable = false;
}

// SetView (0x14011f210): the viewer opens on the LAST page; the original also
// needs the per-page font record (+0x390 != 0), i.e. at least one recorded page
// with includefont. displayed_max stays -1 (no other writer was found).
// The original CBackLog is a CLayer/IDisplayObject: the viewer paints the
// text objects attached to the displayed pages. The port cannot recreate the
// C++ text-object graph, so it renders the current page's text into the named
// layer (stage size/font from the page's recorded font attributes). Margins
// are applied through the wrap width; the exact original layout algorithm is
// not reproduced.
void LuaEngine::RenderBacklogPage() {
    if (!compositor_ || !backlog_bound_) return;
    const auto info = compositor_->GetLayerInfo(backlog_layer_id_);
    if (!info.found) return;
    if (backlog_displayed_min_ < 0 ||
        static_cast<size_t>(backlog_displayed_min_) >= backlog_pages_.size()) {
        compositor_->SetText(backlog_layer_id_, "", 40, 0xffffff);
        return;
    }
    BacklogPage &page = backlog_pages_[static_cast<size_t>(backlog_displayed_min_)];
    float size = 40.0f;
    uint32_t color = 0xffffff;
    if (const auto it = page.font.find("size"); it != page.font.end()) {
        const float parsed = std::strtof(it->second.c_str(), nullptr);
        if (parsed > 0) size = parsed;
    }
    if (const auto it = page.font.find("color"); it != page.font.end()) {
        const unsigned long parsed = std::strtoul(it->second.c_str(), nullptr, 16);
        if (parsed <= 0xffffff) color = static_cast<uint32_t>(parsed);
    }
    // set_margin_top/middle/bottom write ctx+0xc0 +0x398/+0x39c/+0x3a0 as
    // floats (0x1400d2ec7/0x1400d2f92/0x1400d305d). The view layout consumes
    // them; the exact line algorithm is not reproduced, but the text origin can
    // carry the top margin and the scroll offset (SetText's left/top become the
    // layer's content offsets, not its position). The middle margin (line
    // spacing) has no equivalent in the port's text atlas.
    const float wrap = info.width > 1 ? info.width : 0;
    std::map<std::string, std::string> style = page.font;
    char top[32];
    std::snprintf(top, sizeof(top), "%g", backlog_margin_[0] - backlog_scroll_);
    style["left"] = "0";
    style["top"] = top;
    compositor_->SetText(backlog_layer_id_, page.text, size, color, wrap, style);
    page.has_renderable = true;
}

bool LuaEngine::OpenBacklogViewer() {
    // The mode-6 entry raises setonbacklogin even when there is no page to
    // show (0x1400c129a runs after the view setup, whose result is not
    // checked); only the model/view state depends on pages existing.
    const bool opened = !backlog_pages_.empty();
    if (opened) {
        backlog_bound_ = true;
        backlog_displayed_min_ = static_cast<int>(backlog_pages_.size()) - 1;
        // The page layout writes model+0x3a8 (seen as subobject +0x398 from the
        // CDisplayObject at model+0x10, 0x14011f8f0/0x140120183). With one
        // page rendered at a time the port sets max = cursor; the draw loop
        // (0x14011df30) needs min <= max >= 0 to draw anything.
        backlog_displayed_max_ = backlog_displayed_min_;
        backlog_scroll_ = 0;
        backlog_pages_.back().has_renderable = true;
        RenderBacklogPage();
    }
    NotifySetonEvent("setonbacklogin");
    return opened;
}

void LuaEngine::CloseBacklogViewer() {
    const bool was_bound = backlog_bound_;
    ResetBacklogView();
    if (was_bound && compositor_ && compositor_->GetLayerInfo(backlog_layer_id_).found)
        compositor_->SetText(backlog_layer_id_, "", 40, 0xffffff);
    // The mode-6 exit runs the UI-slot dispatch 0x1400c646f after restoring the
    // previous mode.
    NotifySetonEvent("setonbacklogout");
}

// Navigate (0x14011f550): move the current page; returning true means the
// viewer hit a boundary and the caller closes it (0x1400c1ced).
bool LuaEngine::BacklogNavigate(bool back, bool next) {
    if (!backlog_bound_) return true;
    if (back) {
        if (backlog_displayed_min_ <= 0) {
            CloseBacklogViewer();
            return true;
        }
        --backlog_displayed_min_;
    } else if (next) {
        if (backlog_displayed_min_ + 1 >= static_cast<int>(backlog_pages_.size())) {
            CloseBacklogViewer();
            return true;
        }
        ++backlog_displayed_min_;
    }
    if (backlog_displayed_min_ >= 0 &&
        static_cast<size_t>(backlog_displayed_min_) < backlog_pages_.size())
        backlog_pages_[static_cast<size_t>(backlog_displayed_min_)].has_renderable = true;
    backlog_displayed_max_ = backlog_displayed_min_;
    RenderBacklogPage();
    return false;
}

} // namespace artc
