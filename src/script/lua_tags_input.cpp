// lua_tags_input.cpp — input, auto-mode and the seton*/delon* event
// registries.
//
// The framework's key-callback machinery lives here: setonpush routes button
// activation / dialog / UI key handling when a key is pressed, keyconfig
// maps key ids to roles, and the generic setonX/delonX registry stores the
// handler kinds without dedicated engine state (backlog / commandskip /
// controlskip / dirchg / hide / windowbutton ...).
#include "script/lua_engine.h"
#include "audio/audio_channels.h"
#include "log/logger.h"
#include <cstdlib>
#include <sstream>
#include <string>

namespace artc {

bool LuaEngine::TagAutoMode(const std::string &tag, TagAttrs &m) {
    if (m.count("allow")) {
        auto_allowed_ = m["allow"] != "0";
        if (!auto_allowed_) SetAutoMode(false);
    }
    if (m.count("stopbyclick")) auto_stop_click_ = m["stopbyclick"] != "0";
    if (m.count("stopbystop")) auto_stop_stop_ = m["stopbystop"] != "0";
    if (m.count("syncse")) {
        auto_sync_se_.clear();
        std::istringstream list(m["syncse"]);
        std::string key;
        while (std::getline(list, key, ',')) if (!key.empty()) auto_sync_se_.push_back(key);
        auto_timer_.Reset();
    }
    return true;
}

// [exec command=… mode=…] — the engine's command switch. The handler
// (HENPRI.exe 0x1400d5210) compares command's length+bytes against automode /
// skip / backlog / fullscreen / hide / minimize / rclick and reads `mode`.
// This title uses automode (9 sites), skip (25), fullscreen (3) and minimize
// (1); only the first two are engine state, the rest are window commands.
bool LuaEngine::TagExecAutoMode(const std::string &tag, TagAttrs &m) {
    const auto cmd = m.find("command");
    if (cmd == m.end()) return false;
    if (cmd->second == "automode") {
        SetAutoMode(m.count("mode") ? m["mode"] != "0" : !auto_enabled_);
        return true;
    }
    if (cmd->second == "skip") {
        // 0x1400d557d: mode's single byte is compared with '0'; a missing
        // mode toggles the current state (0x1400d55b8 reads ctx+0x49).
        const auto mode = m.find("mode");
        const bool allow = mode == m.end()
                               ? !skip_allowed_
                               : !(mode->second.size() == 1 && mode->second[0] == '0');
        skip_allowed_ = allow;
        skip_mode_ = allow;
        SetCommandSkip(allow);
        return true;
    }
    // Window/system commands (fullscreen/hide/minimize/rclick/backlog) are
    // host concerns. The original toggles fullscreen (0x1400c29e0) and
    // minimizes/restores the window (ShowWindow 6/9); hand them to the host.
    if (cmd->second == "fullscreen" || cmd->second == "minimize" ||
        cmd->second == "hide" || cmd->second == "rclick" ||
        cmd->second == "backlog") {
        if (window_command_handler_) {
            window_command_handler_(cmd->second);
            return true;
        }
        Log(kLogInfo, "exec: window command \"" + cmd->second +
                          "\" has no host handler");
        return true;
    }
    return false;
}

bool LuaEngine::TagAutoModeEvent(const std::string &tag, TagAttrs &m) {
    const auto event = tag.substr(3);
    if (tag.compare(0, 3, "set") == 0) auto_events_[event] = {m.begin(), m.end()};
    else auto_events_.erase(event);
    return true;
}

bool LuaEngine::TagCaption(const std::string &tag, TagAttrs &m) {
    // [caption data=..] — the original sets the window caption from it and
    // clears the title when `data` is absent (operator[] yields ""), so
    // [caption] is not a no-op.
    if (!caption_handler_) {
        Log(kLogInfo, "caption: no host window caption");
        return true;
    }
    const auto it = m.find("data");
    caption_handler_(it == m.end() ? std::string() : it->second);
    return true;
}

bool LuaEngine::TagMouse(const std::string &tag, TagAttrs &m) {
    // [mouse left=.. top=.. hide=.. autohide=..] — the framework warps the
    // pointer onto a button and hides it over the stage.
    const auto hide = m.find("hide");
    if (hide != m.end() && cursor_handler_) cursor_handler_(hide->second != "0");
    const auto left = m.find("left");
    const auto top = m.find("top");
    if (left != m.end() && top != m.end())
        SetMousePoint(static_cast<float>(std::atoi(left->second.c_str())),
                      static_cast<float>(std::atoi(top->second.c_str())));
    const auto autohide = m.find("autohide");
    if (autohide != m.end()) {
        mouse_autohide_ms_ = std::max(0, std::atoi(autohide->second.c_str()));
        if (mouse_autohide_ms_ > 0) {
            mouse_last_active_ms_ = NowMs();
        } else {
            // autohide=0 forces the cursor back on screen (0x1400ca000).
            mouse_cursor_autohidden_ = false;
            if (cursor_handler_) cursor_handler_(false);
        }
    }
    return true;
}

bool LuaEngine::TagKeyConfig(const std::string &tag, TagAttrs &m) {
    // A missing role is a script error in the original (「roleパラメータが
    // 必要です。」, 0x1400c9a4f) and the tag is a no-op — it must not clear the
    // click keys by silently acting as role 0.
    if (!m.count("role") || m["role"].empty()) {
        Log(kLogError, "keyconfig: role attribute required");
        return true;
    }
    auto& keys=key_roles_[std::atoi(m["role"].c_str())];
    keys.clear();
    const auto& list=m["keys"];
    size_t start=0;
    while(start<list.size()) {
        const size_t end=list.find(',',start);
        const auto item=list.substr(start,end==std::string::npos ? end : end-start);
        char* tail=nullptr;
        const long key=std::strtol(item.c_str(),&tail,10);
        if(tail!=item.c_str() && *tail=='\0' && key>=0 && key<InputState::Count)
            keys.insert(static_cast<int>(key));
        if(end==std::string::npos) break;
        start=end+1;
    }
    return true;
}

// "@" / "p" / "clickwait" — pause the native runner until the next tap.
bool LuaEngine::TagClickWait(const std::string &tag, TagAttrs &m) {
    // A click barrier must accept the click, even when the previous wait left
    // accept_input false (timed/se wait): otherwise the runner parks forever.
    wait_accept_input_ = true;
    SetWaiting(true);
    return true;
}

// calllua (framework call_lua()): button exec / p4 callbacks arrive as an
// e:tag {"calllua", function="fn", ...} — e.g. the language buttons'
// exec="langsel_click". The framework convention is fn(e, tag_attrs): the
// attrs table (key/name/btn/...) is param 2 — langsel_click reads p.btn.
// (The asb runner's native calllua lines take the function-only path and
// don't pass through here.)
bool LuaEngine::TagCallLua(const std::string &tag, TagAttrs &m) {
    if (!compositor_) return false;
    if (!m.count("function") || m["function"].empty()) return false;
    if (m["function"] == "fn.pop")
        DoString("local fs=flg and flg.funcstack\n"
             "local c=fn and fn.name and fs and fs[fn.name]\n"
             "e:debug('POP stack='..tostring(fn and fn.name)"
             "..' n='..tostring(c and #c)"
             "..' param='..tostring(fn and fn.param))", "pop");
    std::vector<std::pair<std::string, std::string>> params(m.begin(), m.end());
    CallEvent(m["function"], params, false);
    return true;
}

// [setonsoundfinish]/[delonsoundfinish] — the original packs the *whole* tag
// table into an event object and attaches it to the sound source
// (0x1400df0c0 / 0x1400ae4b0): an id selects an SE channel, no id binds the
// BGM slot. Arming an id that has never existed is a no-op (0x1400dfeb9), and
// the event dispatches through `handler`/`function` or `call`+`file`/`label`.
namespace {
const char kSoundFinishBgm[] = "\x01" "bgm";
} // namespace

bool LuaEngine::TagSoundFinish(const std::string &tag, TagAttrs &m) {
    if (!sounds_) return true;
    const auto id = m.find("id");
    const std::string key = (id == m.end() || id->second.empty())
                                ? std::string(kSoundFinishBgm)
                                : id->second;
    const std::string watch = key == kSoundFinishBgm ? "bgm" : key;
    if (tag == "delonsoundfinish") {
        onsoundfinish_.erase(key);
        soundfinish_seen_.erase(key);
        return true;
    }
    // The channel table must already have the id (0x1400e0b09 / 0x1400dfeb9).
    if (watch != "bgm" && !sounds_->HasChannel(key)) return true;
    onsoundfinish_[key] = {m.begin(), m.end()};
    if (sounds_->IsPlaying(watch)) soundfinish_seen_.insert(key);
    return true;
}

// Framework key-callback registry: setonpush{key=N, function, adv, ui,
// btn} — when key N is pressed the engine calls setonpush_calllua,
// which routes button activation / dialog / UI key handling. Without
// this, tap-driven UI (dialog yes/no, key nav) stays dead.
bool LuaEngine::TagSetOnPush(const std::string &tag, TagAttrs &m) {
    if (!compositor_) return false;
    const auto &ks = m.find("key");
    const int key = ks == m.end() ? 0 : std::atoi(ks->second.c_str());
    if (key > 0) {
        if (tag == "setonpush") {
            onpush_[key] = {m.begin(), m.end()};
        } else {
            onpush_.erase(key);
        }
    }
    return true;
}

// Generic setonX/delonX registry (handler kinds without dedicated state).
// Runs after the exact-name table so dedicated handlers (push /
// soundfinish / automodein/out) keep their own paths; videofinish is
// intentionally unhandled (no engine hook for it yet).
bool LuaEngine::TagGenericSetOn(const std::string &tag, TagAttrs &m) {
    if (!(tag.rfind("seton", 0) == 0 || tag.rfind("delon", 0) == 0)) return false;
    const std::string key = tag.substr(3); // drop the set/del prefix
    // key keeps the "on": setonwindowbutton -> "onwindowbutton", the same
    // shape FireNamedEvent uses for onhidein/onhideout.
    if (key == "onwindowbutton") {
        // The original registers one event per window button through the
        // `button` sub-key (0 close, 1 maximize/restore, 2 minimize).
        const int button = m.count("button") ? std::atoi(m["button"].c_str()) : 0;
        if (tag.compare(0, 3, "set") == 0)
            windowbutton_events_[button] = {m.begin(), m.end()};
        else
            windowbutton_events_.erase(button);
        return true;
    }
    if (key != "push" && key != "soundfinish" && key != "videofinish" &&
        key != "automodein" && key != "automodeout") {
        if (tag.compare(0, 3, "set") == 0)
            named_events_[key] = {m.begin(), m.end()};
        else
            named_events_.erase(key);
    }
    return true;
}

bool LuaEngine::NotifyWindowButton(int button) {
    sysvals_["status.windowbutton"] = std::to_string(button);
    // [avoid windowbutton] policy for the window buttons while avoiding:
    // 0 = swallow, 1 = pass, 2 = close avoid then continue.
    if (avoid_on_) {
        if (avoid_windowbutton_ == 0) return true;
        if (avoid_windowbutton_ == 2) SetAvoid(false);
    }
    const auto it = windowbutton_events_.find(button);
    if (it == windowbutton_events_.end()) return false;
    const auto &attrs = it->second;
    std::vector<std::pair<std::string, std::string>> params(attrs.begin(), attrs.end());
    const auto fn = attrs.find("function");
    if (fn != attrs.end() && !fn->second.empty()) {
        CallEvent(fn->second, params, true);
        return true;
    }
    const auto call = attrs.find("call");
    if (call != attrs.end() && !call->second.empty() && attrs.count("file")) {
        const auto label = attrs.find("label");
        DispatchTag("call", {{"file", attrs.at("file")},
                             {"label", label == attrs.end() ? std::string() : label->second}},
                    false);
        return true;
    }
    return false;
}

} // namespace artc
