// lua_tags_text.cpp — message-layer text pipeline.
//
// Framework (msg/message.lua): chgmsg_adv selects the message text layer
// via e:tag{"chgmsg", id=...}; mw_textloop then emits print{data} rows
// (speaker name / line text) into that layer, rt ends a line, /chgmsg
// closes the selection. Official print rasterizes `data` into the selected
// layer (engine-side text). We accumulate the page, retaining explicit line
// breaks and layer style. The `font` tag records its height on the raw
// stage (TagFontHeightRaw) and runs the full restyle here.
#include "script/lua_engine.h"
#include "render/compositor.h"
#include "script/dialog_request.h"
#include "log/logger.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <string>

namespace artc {

bool LuaEngine::TagFontHeightRaw(lua_State *L) {
    // Message-layer font parameters; the height feeds the engine query
    // get_message_layer_height (see TagVarRaw). Height only — the full
    // `font` handling still runs through the common path (TagFont).
    lua_getfield(L, 2, "height");
    const int h = static_cast<int>(lua_tointeger(L, -1));
    if (h > 0) msg_layer_height_ = h;
    lua_pop(L, 1);
    return false;
}

bool LuaEngine::TagProhibitRaw(lua_State *L) {
    lua_getfield(L, 2, "head");
    const char *head = lua_tostring(L, -1);
    lua_getfield(L, 2, "foot");
    const char *foot = lua_tostring(L, -1);
    if (compositor_)
        compositor_->SetProhibitRules(msg_layer_, head ? head : "", foot ? foot : "");
    lua_pop(L, 2);
    return true;
}

bool LuaEngine::TagWordpartsRaw(lua_State *L) {
    lua_getfield(L, 2, "parts");
    const char *parts = lua_tostring(L, -1);
    if (compositor_) compositor_->SetWordparts(msg_layer_, parts ? parts : "");
    lua_pop(L, 1);
    return true;
}

bool LuaEngine::TagIndentRaw(lua_State *L) {
    lua_getfield(L, 2, "pair");
    const char *pair = lua_tostring(L, -1);
    lua_getfield(L, 2, "range");
    // Missing range defaults to 0 in the original (0x1400d045c), and 0 means
    // "do not indent" in the layout (boot.lua passes range="0" to disable).
    const int range = lua_isnil(L, -1) ? 0 : static_cast<int>(lua_tointeger(L, -1));
    lua_getfield(L, 2, "nest");
    // Presence and a value other than "0" counts as true (0x1400d07e7).
    const char *nestv = lua_tostring(L, -1);
    const bool nest = nestv != nullptr && std::string(nestv) != "0";
    if (compositor_)
        compositor_->SetIndentRules(msg_layer_, pair ? pair : "", range, nest);
    lua_pop(L, 3);
    return true;
}

bool LuaEngine::TagFont(const std::string &tag, TagAttrs &m) {
    if (!compositor_) return false;
    // [fontdefault] supplies fallbacks for any attribute the tag omits.
    std::map<std::string, std::string> merged = font_defaults_;
    for (const auto &kv : m) merged[kv.first] = kv.second;
    // Load the face once. The tag restyles the CURRENT chgmsg layer;
    // fonts with show=none belong to hidden/off-screen slots (e.g.
    // top=-5 measure slots) and must never become the visible layout.
    if (!font_loaded_) {
        auto face = merged.find("face");
        if (face != merged.end()) {
            compositor_->SetPackManager(packs_);
            if (compositor_->LoadFont(
                    ResolvePackPath(face->second)))
                font_loaded_ = true;
        }
    }
    if (!msg_layer_.empty()) {
        // [font] saves the slot's current style unless stack=0; [/font] pops
        // it. The framework relies on this for temporary `color=` spans
        // (system/msg/message.lua wraps each read-name print in font//font),
        // so without the pop the read colour would leak into later names.
        if (!(m.count("stack") && m.at("stack") == "0")) {
            FontFrame frame;
            frame.attrs = font_of_[msg_layer_];
            const auto base = font_base_size_.find(msg_layer_);
            if (base != font_base_size_.end()) {
                frame.base_size = base->second;
                frame.has_base = true;
            }
            frame.transient = font_size_transient_.count(msg_layer_) != 0;
            font_stack_[msg_layer_].push_back(std::move(frame));
        }
        const bool full_face = m.count("face") || m.count("width") || m.count("top");
        for (const auto& kv : merged) font_of_[msg_layer_][kv.first] = kv.second;
        if (full_face) {
            if (merged.count("size")) font_base_size_[msg_layer_] = merged["size"];
            font_size_transient_.erase(msg_layer_);
        } else if (m.count("size")) {
            font_size_transient_[msg_layer_] = true;
        }
    }
    auto hidden = merged.find("show");
    if (hidden != merged.end() && hidden->second == "none") return true;
    auto &slot = [&]() -> std::map<std::string, std::string> & {
        auto w = merged.find("width");
        return (w != merged.end() && std::atof(w->second.c_str()) >= 700)
                   ? font_main_
                   : font_name_;
    }();
    slot = merged;
    return true;
}

bool LuaEngine::TagFontDefault(const std::string &tag, TagAttrs &m) {
    if (!compositor_) return false;
    font_defaults_ = {m.begin(), m.end()};
    return true;
}

bool LuaEngine::TagFontInit(const std::string &tag, TagAttrs &m) {
    if (!compositor_) return false;
    if (std::getenv("ARTC_LAYER_TRACE"))
        Log(kLogInfo, "fontinit: layer=" + msg_layer_ + " had=" +
                          std::to_string(font_of_.count(msg_layer_) ? font_of_[msg_layer_].size() : 0) +
                          " size=" +
                          (font_of_.count(msg_layer_) && font_of_[msg_layer_].count("size")
                               ? font_of_[msg_layer_]["size"] : std::string("-")));
    // Reset the current font state only. Per-layer rects registered by
    // earlier chgmsg+font pairs must survive, or every set_textfont
    // call would wipe the geometry of the layers before it. Declared
    // fontdefault values remain available after resetting current overrides.
    font_main_.clear();
    font_name_.clear();
    if (!msg_layer_.empty()) {
        font_of_.erase(msg_layer_);
        font_stack_.erase(msg_layer_);
    }
    return true;
}

// [/font] — restore the style [font] saved (HENPRI.exe 0x1400cd850 pops the
// per-slot stack). Falling back to "erase the slot" keeps the old behaviour
// when no frame was pushed (stack=0, or a stray close).
bool LuaEngine::TagFontClose(const std::string &tag, TagAttrs &m) {
    if (!compositor_) return false;
    if (msg_layer_.empty()) return true;
    auto stack = font_stack_.find(msg_layer_);
    if (stack != font_stack_.end() && !stack->second.empty()) {
        FontFrame frame = std::move(stack->second.back());
        stack->second.pop_back();
        font_of_[msg_layer_] = std::move(frame.attrs);
        if (frame.has_base) font_base_size_[msg_layer_] = frame.base_size;
        else font_base_size_.erase(msg_layer_);
        if (frame.transient) font_size_transient_[msg_layer_] = true;
        else font_size_transient_.erase(msg_layer_);
        return true;
    }
    font_of_.erase(msg_layer_);
    return true;
}

// [glyph] — configure the glyph attached to the current message layer
// (0x1400d31e0): `layer` names it, `left`/`top` position it immediately,
// `rplayer`/`rpleft`/`rptop` describe the replacement shown on an `rp`
// (page-clear) and `homing` makes the layer follow the text pen. Every
// attribute is optional: a missing `layer` keeps the recorded name, a missing
// `rplayer` clears the active flag, a missing `homing` keeps the last value.
bool LuaEngine::TagGlyph(const std::string &tag, TagAttrs &m) {
    if (!compositor_ || msg_layer_.empty()) return false;
    GlyphState &g = glyphs_[msg_layer_];
    const auto layer = m.find("layer");
    if (layer == m.end()) {
        g.has_layer = false;
    } else if (!layer->second.empty()) {
        g.has_layer = true;
        g.layer = layer->second;
    }
    const auto rplayer = m.find("rplayer");
    if (rplayer == m.end()) {
        g.active = g.has_layer;
    } else if (!rplayer->second.empty()) {
        g.active = true;
        g.rplayer = rplayer->second;
    }
    bool moved = false;
    const auto left = m.find("left");
    if (left != m.end()) { g.left = std::atoi(left->second.c_str()); g.has_left = true; moved = true; }
    const auto top = m.find("top");
    if (top != m.end()) { g.top = std::atoi(top->second.c_str()); g.has_top = true; moved = true; }
    const auto homing = m.find("homing");
    if (homing != m.end())
        g.homing = !(homing->second.size() == 1 && homing->second[0] == '0');
    if (g.has_layer && moved && !g.homing)
        compositor_->SetProps(g.layer, {{"left", std::to_string(g.left)},
                                        {"top", std::to_string(g.top)}});
    SyncGlyph(msg_layer_);
    return true;
}

// Apply the current message layer's glyph record: homing parks the layer at
// the text pen (the original attaches it to the text layer so it advances with
// the pen); otherwise the scripted left/top were already written.
void LuaEngine::SyncGlyph(const std::string &text_id) {
    if (!compositor_ || text_id.empty()) return;
    const auto it = glyphs_.find(text_id);
    if (it == glyphs_.end() || !it->second.has_layer || it->second.layer.empty()) return;
    const GlyphState &g = it->second;
    if (g.homing) {
        compositor_->HomeLayerToTextPen(text_id, g.layer);
    } else if (g.has_left || g.has_top) {
        compositor_->SetProps(g.layer, {{"left", std::to_string(g.left)},
                                        {"top", std::to_string(g.top)}});
    }
}

bool LuaEngine::TagChgMsg(const std::string &tag, TagAttrs &m) {
    if (!compositor_) return false;
    auto it = m.find("id");
    // Temporary selections (icons, names, UI text) nest inside the active
    // scenario message. /chgmsg must return to that caller's layer. The
    // original pushes unless `stack` is present and exactly "0"
    // (0x1400d1b62–0x1400d1c30).
    const auto stack = m.find("stack");
    if (!(stack != m.end() && stack->second == "0"))
        msg_layer_stack_.push_back(msg_layer_);
    if (it == m.end()) {
        // No id: the original selects a fresh anonymous layer named after a
        // random number (0x1400d1c7a) so it can never collide. A counter is
        // deterministic and serves the same purpose.
        msg_layer_ = "msg_" + std::to_string(++anon_msg_layer_);
    } else {
        msg_layer_ = it->second;
    }
    // Selecting the slot again starts a new message: drop the previous line's
    // "size" override so a shouted line does not resize the rest of the scene.
    if (!msg_layer_.empty() && font_size_transient_.count(msg_layer_)) {
        font_size_transient_.erase(msg_layer_);
        const auto base = font_base_size_.find(msg_layer_);
        if (base != font_base_size_.end()) {
            font_of_[msg_layer_]["size"] = base->second;
        } else {
            font_of_[msg_layer_].erase("size");
        }
    }
    // First selection of this slot: its font stack is empty, so the active
    // font becomes the global default (0x1400d1eb9). Only meaningful when the
    // script declared a fontdefault; without one we keep the visible-slot
    // fallback (documented deviation) instead of resetting to engine defaults.
    if (!msg_layer_.empty() && font_slots_seen_.insert(msg_layer_).second &&
        !font_defaults_.empty()) {
        font_of_[msg_layer_] = font_defaults_;
        font_base_size_.erase(msg_layer_);
        font_size_transient_.erase(msg_layer_);
        font_stack_[msg_layer_].clear();
    }
    sysvals_["current_message_layer"] = msg_layer_;
    if (const auto layered = m.find("layered"); layered != m.end())
        compositor_->SetMessageLayered(msg_layer_, layered->second != "0");
    return true;
}

bool LuaEngine::TagScetween(const std::string &tag, TagAttrs &m) {
    if (!compositor_) return false;
    compositor_->SetTextTween(msg_layer_, m);
    return true;
}

bool LuaEngine::TagChgMsgEnd(const std::string &tag, TagAttrs &m) {
    if (!compositor_) return false;
    if (msg_layer_stack_.empty()) {
        // The original only logs ("message layer stack is empty") and keeps
        // the current layer; clearing it made the next print vanish.
        Log(kLogDebug, "chgmsg: message layer stack is empty");
        return true;
    }
    msg_layer_ = msg_layer_stack_.back();
    msg_layer_stack_.pop_back();
    sysvals_["current_message_layer"] = msg_layer_;
    return true;
}

bool LuaEngine::TagRp(const std::string &tag, TagAttrs &m) {
    if (!compositor_ || msg_layer_.empty()) return false;
    // The page boundary finalizes the finished message page into the backlog
    // model before the layer text is cleared (0x1400ccd40 → 0x14011e3c0).
    AppendBacklogPage(m);
    msg_text_.erase(msg_layer_);
    compositor_->SetText(msg_layer_, "", 40, 0xffffff);
    // An `rp` print item repositions the replacement layer (0x1400b6b3b).
    if (const auto it = glyphs_.find(msg_layer_); it != glyphs_.end() &&
        !it->second.rplayer.empty()) {
        const auto rl = m.find("rpleft");
        const auto rt = m.find("rptop");
        if (rl != m.end()) it->second.left = std::atoi(rl->second.c_str());
        if (rt != m.end()) it->second.top = std::atoi(rt->second.c_str());
        compositor_->SetProps(it->second.rplayer,
                              {{"left", std::to_string(it->second.left)},
                               {"top", std::to_string(it->second.top)}});
    }
    // A homing glyph follows the pen, so a cleared page returns it to the
    // pen origin (the compositor resets the pen with the empty text).
    SyncGlyph(msg_layer_);
    return true;
}

bool LuaEngine::TagRuby(const std::string &tag, TagAttrs &m) {
    if (!compositor_ || msg_layer_.empty()) return false;
    auto& page=msg_text_[msg_layer_];
    if (!page.ruby_active) {
        page.ruby_active=true; page.ruby_start=page.text.size(); page.ruby_text=m["text"];
    }
    return true;
}

bool LuaEngine::TagRubyEnd(const std::string &tag, TagAttrs &m) {
    if (!compositor_ || msg_layer_.empty()) return false;
    auto& page=msg_text_[msg_layer_];
    if (page.ruby_active) {
        page.ruby_active=false;
        page.ruby.push_back({page.ruby_start,page.text.size()-page.ruby_start,page.ruby_text});
        DispatchTag("print",{{"data",""}});
    }
    return true;
}

bool LuaEngine::TagPrint(const std::string &tag, TagAttrs &m) {
    if (!compositor_ || msg_layer_.empty()) return false;
    auto& page = msg_text_[msg_layer_];
    auto& text = page.text;
    text += m["data"];
    if (page.ruby_active) return true;
    // A layer's explicit style wins over declared game defaults. For a new
    // layer, resolve defaults per attribute: a declared size must not borrow
    // a title's size, while face/color-only defaults retain the visible slot's
    // unspecified legacy attributes.
    const auto fo = font_of_.find(msg_layer_);
    std::map<std::string, std::string> fr = font_defaults_;
    if (fo != font_of_.end()) {
        for (const auto& kv : fo->second) fr[kv.first] = kv.second;
    } else {
        const auto& visible = msg_layer_.find("name") != std::string::npos ? font_name_ : font_main_;
        for (const auto& kv : visible) fr.emplace(kv);
    }
    const float size =
        fr.count("size") ? std::atof(fr.at("size").c_str()) : 40.f;
    if (fr.count("face"))
        compositor_->LoadFont(ResolvePackPath(fr.at("face")));
    uint32_t color = 0xFFFFFF;
    if (fr.count("color"))
        color = static_cast<uint32_t>(
            strtoul(fr.at("color").c_str(), nullptr, 16));
    float wrap = 0;
    std::string wrap_src = "none";
    {
        auto we = fr.find("width");
        if (we != fr.end()) { wrap = std::atof(we->second.c_str()); wrap_src = "rect"; }
        if (wrap <= 10 || wrap > 2000) {
            // The per-layer rect may be missing for the message body
            // layer; fall back to a sane message-window line width so
            // long lines wrap inside the window instead of spilling to
            // the right edge. ~850 stage units fits a 1280 stage with a
            // 284 left margin and leaves a right margin.
            wrap = 850.0f; wrap_src = "default";
        }
        Log(kLogInfo, "print: layer=" + msg_layer_ + " wrap=" +
                          std::to_string((int)wrap) + "(" + wrap_src + ") size=" +
                          std::to_string((int)size));
    }
    compositor_->SetText(
            msg_layer_, text, size, color, wrap, fr, page.ruby);

    // [print] overflow. The original's put_text returns -2 when the text no
    // longer fits the message layer's surface (HENPRI.exe 0x1400cc5c0): it
    // sets s.overflowed and, when the font's overflow flag is off, pages by
    // queueing "@" (click wait), "rp" (clear) and a print of the unconsumed
    // remainder (0x1400cc75f–0x1400cca22). With overflow on, the surface
    // simply clips (the flag is 1 everywhere in this title).
    const auto box = fr.find("height");
    const float box_h = box != fr.end() ? std::atof(box->second.c_str()) : 0.0f;
    if (box_h > 1.0f) {
        const auto info = compositor_->GetLayerInfo(msg_layer_);
        if (info.found && info.height > box_h + 1.0f) {
            sysvals_["overflowed"] = "1";
            const bool allow_overflow =
                !(fr.count("overflow") && fr.at("overflow") == "0");
            if (!allow_overflow && !page.ruby_active) {
                // Longest UTF-8 prefix that still fits the layer box.
                const size_t full = text.size();
                size_t lo = 0, hi = full;
                while (lo < hi) {
                    size_t mid = lo + (hi - lo + 1) / 2;
                    while (mid < full && mid > lo &&
                           (static_cast<unsigned char>(text[mid]) & 0xC0) == 0x80)
                        --mid;
                    if (mid <= lo) break;
                    compositor_->SetText(msg_layer_, text.substr(0, mid), size,
                                         color, wrap, fr, page.ruby);
                    const auto probe = compositor_->GetLayerInfo(msg_layer_);
                    if (probe.found && probe.height <= box_h + 1.0f) lo = mid;
                    else hi = mid - 1;
                }
                if (lo == 0) {
                    // The original drops a fragment that cannot fit a single
                    // line and logs it (0x1400cc744).
                    Log(kLogWarn, "print: fragment does not fit the message layer, dropped");
                    text.clear();
                    page.ruby.clear();
                    compositor_->SetText(msg_layer_, "", size, color, wrap, fr, page.ruby);
                    return true;
                }
                const std::string remainder = text.substr(lo);
                text.resize(lo);
                page.ruby.erase(
                    std::remove_if(page.ruby.begin(), page.ruby.end(),
                                   [lo](const TextRuby &r) { return r.start + r.length > lo; }),
                    page.ruby.end());
                compositor_->SetText(msg_layer_, text, size, color, wrap, fr, page.ruby);
                EnqueueTag("@", {});
                EnqueueTag("rp", {});
                EnqueueTag("print", {{"data", remainder}});
                Log(kLogInfo, "print: page overflow, queued " +
                                  std::to_string(remainder.size()) + " bytes");
            }
        }
    }
    // The glyph follows the pen after every print (0x1400b6e71 attaches it
    // to the text layer; we re-home when the text grew).
    SyncGlyph(msg_layer_);
    return true;
}

bool LuaEngine::TagRt(const std::string &tag, TagAttrs &m) {
    if (!compositor_ || msg_layer_.empty()) return false;
    auto& text = msg_text_[msg_layer_].text;
    // omitblankline: the original treats it as true unless the value is a
    // single byte '0' (0x1400cc? — ENGINE-REVERSE §1.5.4, audit-text). When
    // true and the line already ends in a break, the blank line is dropped.
    const auto omit = m.find("omitblankline");
    const bool omit_blank = omit != m.end() && omit->second != "0";
    if (!(omit_blank && !text.empty() && text.back() == '\n')) text += '\n';
    return true;
}

bool LuaEngine::TagLink(const std::string &tag, TagAttrs &m) {
    if (!compositor_) return false;
    link_active_ = true;
    link_enabled_ = true;
    link_file_ = m.count("file") ? m["file"] : std::string();
    link_label_ = m.count("label") ? m["label"] : std::string();
    return true;
}

bool LuaEngine::TagLinkEnd(const std::string &tag, TagAttrs &m) {
    if (!compositor_) return false;
    link_active_ = false;
    return true;
}

bool LuaEngine::TagLinkDisable(const std::string &tag, TagAttrs &m) {
    if (!compositor_) return false;
    link_enabled_ = false;
    return true;
}

bool LuaEngine::TagLinkEnable(const std::string &tag, TagAttrs &m) {
    if (!compositor_) return false;
    link_enabled_ = true;
    return true;
}

// Native host dialog (framework tag_dialog): message-only alert, yes/no
// confirm (varname), or text input (textfield). The host fills
// text/accepted; we write the result variables back.
bool LuaEngine::TagDialog(const std::string &tag, TagAttrs &m) {
    if (!compositor_) return false;
    DialogRequest req;
    req.title = m.count("title") ? m["title"] : std::string();
    req.message = m.count("message") ? m["message"] : std::string();
    req.textfield = m.count("textfield") ? m["textfield"] : std::string();
    req.textfieldsize = m.count("textfieldsize")
                            ? std::atoi(m["textfieldsize"].c_str()) : 0;
    req.has_input = !req.textfield.empty();
    const std::string varname = m.count("varname") ? m["varname"] : std::string();
    req.has_result = !varname.empty();
    if (dialog_handler_) dialog_handler_(req);
    else Log(kLogWarn, "dialog: no host handler; treating as dismissed");
    if (!req.textfield.empty()) vars_[req.textfield] = req.text;
    if (!varname.empty()) vars_[varname] = req.accepted ? "1" : "0";
    Log(kLogInfo, "dialog: kind=" +
                      std::string(req.has_input ? "input"
                                                : (req.has_result ? "confirm" : "alert")) +
                      " accepted=" + (req.accepted ? "1" : "0") +
                      " len=" + std::to_string(req.text.size()));
    return true;
}

} // namespace artc
