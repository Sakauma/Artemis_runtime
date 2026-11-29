#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>
namespace artc {
using VariableBank = std::map<std::string, std::string>;
struct SavedCommand {
    std::string name;
    std::map<std::string,std::string> attrs;
    bool operator==(const SavedCommand& other) const {
        return name == other.name && attrs == other.attrs;
    }
};
struct NativeSave {
    std::map<std::string,std::string> variables;
    std::vector<SavedCommand> layers;
    // Layers keep their native grouping (command-journal map keyed by layer
    // id); `layers` is the flattened view for callers that do not care.
    std::map<std::string,std::vector<SavedCommand>> layer_sets;
    std::map<std::string,std::vector<SavedCommand>> text;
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
