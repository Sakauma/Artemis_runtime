#pragma once

#include "save/native_save.h"
#include "util/save_storage.h"

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace artc {

struct CheckpointWait {
    bool waiting = false, timed = false, accept_input = false;
    bool announced = false, sound = false, transition = false;
    std::string sound_key, video_key;
    uint64_t remaining_ms = 0;
    double auto_elapsed = -1;
};

struct CheckpointFrame {
    std::string file;
    size_t pc = 0;
    bool halted = false, macro_scope = false;
    CheckpointWait wait;
};

struct CheckpointFlow {
    std::string current_file;
    size_t pc = 0;
    bool loaded = false, halted = false, pc_pending = false;
    CheckpointWait wait;
    std::vector<CheckpointFrame> frames;
    std::map<std::string, std::string> global_labels;
};

using CheckpointScopes =
    std::vector<std::vector<std::pair<std::string, std::pair<bool, std::string>>>>;

// [backloglayer] model state. The original persists the four config bytes in
// the save root (fields 0x3e/0x34/0x3d/0x11) and the pages through the model's
// own ISerializable (CPage = 4 floats + annotation); the port's CPU UI also
// needs the page text/font, so those are stored as an extension.
struct CheckpointBacklogPage {
    float rect[4] = {0, 0, 0, 0};
    std::string annotation;
    std::string text;
    float offset = 0;
    std::map<std::string, std::string> font;
    bool operator==(const CheckpointBacklogPage& other) const {
        return rect[0] == other.rect[0] && rect[1] == other.rect[1] &&
               rect[2] == other.rect[2] && rect[3] == other.rect[3] &&
               annotation == other.annotation && text == other.text &&
               offset == other.offset && font == other.font;
    }
};
struct CheckpointBacklog {
    std::string layer_id = "backlog";
    bool write = true;
    bool include_font = true;
    bool allow = false;
    std::vector<CheckpointBacklogPage> pages;
    bool operator==(const CheckpointBacklog& other) const {
        return layer_id == other.layer_id && write == other.write &&
               include_font == other.include_font && allow == other.allow &&
               pages == other.pages;
    }
};

struct CheckpointV2 {
    VariableBank variables;
    CheckpointFlow flow;
    CheckpointScopes scopes;
    std::vector<SavedCommand> scene;
    // Audible state ([splay]/[seplay]/[span]/[sepan]/[setonsoundfinish…]) so a
    // load restores BGM and SE; the original keeps the same tags in its save
    // object and replays them with r8b=1 (0x140121330).
    std::vector<SavedCommand> audio;
    // Optional trailing section (older saves lack it), like `audio`.
    CheckpointBacklog backlog;
};

inline bool operator==(const CheckpointWait& a, const CheckpointWait& b) {
    return a.waiting == b.waiting && a.timed == b.timed &&
           a.accept_input == b.accept_input && a.announced == b.announced &&
           a.sound == b.sound && a.transition == b.transition &&
           a.sound_key == b.sound_key && a.video_key == b.video_key &&
           a.remaining_ms == b.remaining_ms && a.auto_elapsed == b.auto_elapsed;
}
inline bool operator==(const CheckpointFrame& a, const CheckpointFrame& b) {
    return a.file == b.file && a.pc == b.pc && a.halted == b.halted &&
           a.macro_scope == b.macro_scope && a.wait == b.wait;
}
inline bool operator==(const CheckpointFlow& a, const CheckpointFlow& b) {
    return a.current_file == b.current_file && a.pc == b.pc &&
           a.loaded == b.loaded && a.halted == b.halted &&
           a.pc_pending == b.pc_pending && a.wait == b.wait &&
           a.frames == b.frames && a.global_labels == b.global_labels;
}

bool EncodeCheckpointV2(const CheckpointV2&, std::vector<uint8_t>&, std::string&);
bool DecodeCheckpointV2(const std::vector<uint8_t>&, CheckpointV2&, std::string&);

} // namespace artc
