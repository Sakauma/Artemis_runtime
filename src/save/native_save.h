#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>
namespace artc {
using VariableBank = std::map<std::string, std::string>;

// Root field reserved by this port for the ARCV v2 checkpoint that rides along
// with a native BOWS file. The original deserializer is directory-driven and
// ignores unknown root ids, and the payload is self-identifying ("ARCV"), so a
// native file stays readable while our loader keeps the extra state (flow
// wait/macro scopes, backlog pages, audio replay list, lyevent registrations,
// text replay journal) that the native fields do not express.
inline constexpr uint32_t kNativeSidecarField = 200;
struct SavedCommand {
    std::string name;
    std::map<std::string,std::string> attrs;
    bool operator==(const SavedCommand& other) const {
        return name == other.name && attrs == other.attrs;
    }
};
// Native script-VM command record: BOWS root field 3/4 caret -> field 8
// "Command" object (serializer 0x1400a2a90). `line` is the source line number
// shown by debugprint, not the executable index in `NativeCaret::line`.
struct NativeCommand {
    uint32_t line = 0;
    std::string name;
    std::map<std::string, std::string> attrs;
    bool operator==(const NativeCommand& other) const {
        return line == other.line && name == other.name && attrs == other.attrs;
    }
};

// Script cursor: engine class CArtemis::CCaret (serializer 0x1400b5e20).
// Root field 3 stores the current caret; root field 4 stores the return-address
// stack (bottom -> top). `line` is the executable-line index used by the
// original VM: labels are excluded, tags/commands are counted from zero.
struct NativeCaret {
    uint32_t state = 0;       // CCaret+0x108
    uint32_t prev_state = 0;  // CCaret+0x10c
    std::string file;         // CCaret+0x08
    uint32_t line = 0;        // CCaret+0x28 (executable-line index)
    std::vector<NativeCaret> children;  // CCaret+0x80 (nested call blocks)
    NativeCommand command;              // CCaret+0xa8 (command being executed)
    bool operator==(const NativeCaret& other) const {
        return state == other.state && prev_state == other.prev_state &&
               file == other.file && line == other.line &&
               children == other.children && command == other.command;
    }
};

// BOWS root script-VM state. The scalar flags are the interpreter's input/UI
// switches; only field 3/4 need to be replayed to resume the VM cursor. Saves
// without these fields remain valid (has_* stays false).
struct NativeVmState {
    bool has_current = false;
    bool has_stack = false;
    bool has_macros = false;
    bool has_rclick = false;
    NativeCaret current;                 // field 3
    std::vector<NativeCaret> stack;      // field 4
    std::vector<std::string> macros;     // field 36 (macro file stack)
    std::string rclick_script;           // field 51 ("rclick.iet")
    uint8_t automode = 0;                // field 1 (automode allow)
    uint8_t skip = 0;                    // field 2 (skip master switch)
    uint8_t rclick_allow = 0;            // field 6 (rclick menu allow)
    uint32_t autosave_mode = 0;          // field 5 (0/1/2)
    bool operator==(const NativeVmState& other) const {
        return has_current == other.has_current && has_stack == other.has_stack &&
               has_macros == other.has_macros && has_rclick == other.has_rclick &&
               current == other.current && stack == other.stack &&
               macros == other.macros && rclick_script == other.rclick_script &&
               automode == other.automode && skip == other.skip &&
               rclick_allow == other.rclick_allow &&
               autosave_mode == other.autosave_mode;
    }
};

struct NativeSave {
    std::map<std::string,std::string> variables;
    std::vector<SavedCommand> layers;
    // Layers keep their native grouping (command-journal map keyed by layer
    // id); `layers` is the flattened view for callers that do not care.
    std::map<std::string,std::vector<SavedCommand>> layer_sets;
    std::map<std::string,std::vector<SavedCommand>> text;
    NativeVmState vm;
    // Optional ARCV v2 checkpoint bytes (raw field 200). Present on saves
    // written by this port; absent on original/native files.
    bool has_sidecar = false;
    std::vector<uint8_t> sidecar;
};
struct NativeGlobals {
    std::map<std::string,std::string> variables;
    std::map<std::string,std::vector<uint32_t>> read_lines;
};
// BOWS v1003: zlib envelope around CSerializer data plus its field directory.
// This is an importer. It does not claim that a compatibility save can be
// exported to an original engine, nor discard/overwrite unknown native fields.
// Outputs are replaced only after the entire supported structure validates.
bool DecodeNativeSave(const std::vector<uint8_t>& file, NativeSave& out, std::string& error);
// BOWG uses the same envelope/directory, with read-line sets in field 1 and
// global variables in field 2. Parsing does not alter the original file.
bool DecodeNativeGlobals(const std::vector<uint8_t>& file, NativeGlobals& out, std::string& error);
// BOWX (Artemis 2023, e.g. HENPRI Rev.3139) system bank: the same 1003 zlib
// envelope as BOWS, but the variable list lives in the root object's field 1
// as a plain string map instead of the nested BOWS bank object.
bool DecodeNativeSystemBank(const std::vector<uint8_t>& file, VariableBank& out, std::string& error);

// ---- encoders (native write-back) ----------------------------------------
// Same 1003 envelope/directory shape the decoders accept. `bowx` selects the
// Artemis 2023 signature (HENPRI writes BOWX; older builds write BOWS).
bool EncodeNativeSystemBank(const VariableBank& vars, bool bowx,
                            std::vector<uint8_t>& out, std::string& error);
bool EncodeNativeSave(const NativeSave& save, std::vector<uint8_t>& out,
                      std::string& error);
bool EncodeNativeGlobals(const NativeGlobals& globals, std::vector<uint8_t>& out,
                         std::string& error);
}
