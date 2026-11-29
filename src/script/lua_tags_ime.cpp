// lua_tags_ime.cpp — [ime] (HENPRI.exe handler 0x1400d3a30) and the host text
// input session it opens.
//
// Original semantics (notes/ime-backend-spec.md):
//   * type=="field" creates a real Win32 EDIT child window (0x1401909c1); the
//     system IME owns composition/candidates. Any other type is an IME overlay
//     the engine paints itself (0xd0 object).
//   * both branches park the interpreter at state 4 (ctx+0xc70=4, old value
//     saved in ctx+0xc74), write the variable named by `varname` on every
//     character (field: WM_CHAR, 0x14019086d; overlay: 0x140173410) and finish
//     only on Enter (0x1401908ac ignores Enter within the first 1000 ms so the
//     keystroke that opened the session does not commit it).
//   * there is no cancel/focus-loss exit path; calling [ime] again releases the
//     previous object first (0x1400d3dc8-0x1400d3ddb).
//   * no attribute is mandatory and the handler emits no script error.
//
// This port replaces the OS control with a host backend (NSTextField overlay
// on macOS, InputMethodManager on Android). The engine keeps the wait state,
// the rect, the realtime writeback and the finish rules.
#include "script/lua_engine.h"
#include "log/logger.h"

#include <cstdlib>
#include <string>

namespace artc {

namespace {
// Enter within the first second of the session is ignored: the original checks
// "now - opened_at > 1000" before calling the completion callback
// (0x1401908ac, opened_at written at 0x14019042a).
constexpr double kImeCommitDelayMs = 1000.0;
} // namespace

bool LuaEngine::TagIme(const std::string &tag, TagAttrs &m) {
    TextInputRequest request;
    // `type` is compared with "field" (length 5 + byte-wise compare,
    // 0x1400d3b34-0x1400d3b71); everything else takes the overlay branch.
    const auto type = m.find("type");
    request.field = type != m.end() && type->second == "field";
    // The rect is read only by the field branch in the original, atoi with a
    // missing attribute becoming 0 and no range validation (0x1400d3c6a).
    if (request.field) {
        auto int_attr = [&](const char *name) {
            const auto it = m.find(name);
            return it == m.end() ? 0 : std::atoi(it->second.c_str());
        };
        request.left = static_cast<float>(int_attr("left"));
        request.top = static_cast<float>(int_attr("top"));
        request.width = static_cast<float>(int_attr("width"));
        request.height = static_cast<float>(int_attr("height"));
    }
    request.initial = m.count("default") ? m["default"] : std::string();
    request.varname = m.count("varname") ? m["varname"] : std::string();

    // A second [ime] replaces the previous session (release it, keep waiting).
    if (text_input_active_) {
        if (text_input_backend_) text_input_backend_->Close();
        text_input_active_ = false;
        text_input_finished_ = true;
    }
    text_input_request_ = request;
    text_input_active_ = true;
    text_input_finished_ = false;
    text_input_opened_ms_ = NowMs();
    // Seed the realtime-write cache with the initial text: the original only
    // writes `varname` on an actual character, not when the field is opened.
    text_input_written_ = request.initial;
    text_input_saved_accept_ = wait_accept_input_;
    wait_accept_input_ = false;   // state 4 cannot be skipped by a click
    SetWaiting(true);
    if (text_input_backend_) {
        text_input_backend_->Open(request);
        Log(kLogInfo, std::string("ime: ") + (request.field ? "field" : "overlay") +
                          " opened var='" + request.varname + "' rect=" +
                          std::to_string((int)request.left) + "," +
                          std::to_string((int)request.top) + " " +
                          std::to_string((int)request.width) + "x" +
                          std::to_string((int)request.height));
    } else {
        // No platform text control: complete with the declared default instead
        // of hanging the script forever (headless/embedded fallback).
        Log(kLogWarn, "ime: no host text-input backend; completing with default");
        FinishTextInput(true, request.initial);
    }
    return true;
}

void LuaEngine::FinishTextInput(bool commit, const std::string &text) {
    if (!text_input_active_ && text_input_finished_) return;
    if (commit && !text_input_request_.varname.empty())
        vars_[text_input_request_.varname] = text;
    if (text_input_backend_) text_input_backend_->Close();
    text_input_active_ = false;
    text_input_finished_ = true;
    wait_accept_input_ = text_input_saved_accept_;
    SetWaiting(false);
    Log(kLogInfo, "ime: finished commit=" + std::string(commit ? "1" : "0") +
                      " len=" + std::to_string(text.size()));
}

// Called once per frame (RunEnterFrame). Mirrors the original input pump
// (0x1400c27d0 → 0x1400c28c5): keep the control on the rect, mirror the text
// into `varname` as it changes, and finish on Enter after the 1 s guard.
void LuaEngine::PollTextInput() {
    if (!text_input_active_ || !text_input_backend_) return;
    text_input_backend_->SetRect(text_input_request_);
    const TextInputState state = text_input_backend_->Poll();
    if (state.closed) {
        // The host dropped the session (window teardown); treat the current
        // text as committed rather than leaving the script parked.
        FinishTextInput(true, state.text);
        return;
    }
    if (!text_input_request_.varname.empty() && state.text != text_input_written_) {
        vars_[text_input_request_.varname] = state.text;
        text_input_written_ = state.text;
    }
    if (state.committed) {
        if (NowMs() - text_input_opened_ms_ < kImeCommitDelayMs) {
            // The keystroke that opened the session must not commit it.
            Log(kLogInfo, "ime: Enter ignored inside the open guard");
            return;
        }
        FinishTextInput(true, state.text);
    }
}

} // namespace artc
