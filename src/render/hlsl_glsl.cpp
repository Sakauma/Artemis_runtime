#include "render/hlsl_glsl.h"

#include <algorithm>
#include <cctype>
#include <regex>
#include <string>
#include <vector>

namespace artc {
namespace {

// Remove // and /* */ comments. Artemis PC effect files are Shift-JIS, and
// their comment bytes are not valid UTF-8 — the GLSL compiler rejects them, so
// comments are dropped (newlines preserved so line numbers stay meaningful).
std::string StripComments(const std::string &src) {
    std::string out;
    out.reserve(src.size());
    for (size_t i = 0; i < src.size(); ++i) {
        if (src[i] == '/' && i + 1 < src.size() && src[i + 1] == '/') {
            while (i < src.size() && src[i] != '\n') ++i;
            if (i < src.size()) out += '\n';
            continue;
        }
        if (src[i] == '/' && i + 1 < src.size() && src[i + 1] == '*') {
            i += 2;
            while (i + 1 < src.size() && !(src[i] == '*' && src[i + 1] == '/')) {
                if (src[i] == '\n') out += '\n';
                ++i;
            }
            i += 1;
            continue;
        }
        out += src[i];
    }
    return out;
}

// Index of the bracket closing s[open]; npos when unbalanced.
size_t Matching(const std::string &s, size_t open, char op, char cl) {
    if (open >= s.size() || s[open] != op) return std::string::npos;
    int depth = 0;
    for (size_t i = open; i < s.size(); ++i) {
        if (s[i] == op) ++depth;
        else if (s[i] == cl) { if (--depth == 0) return i; }
    }
    return std::string::npos;
}

// Remove a function definition (`void vs(...) { ... }`) including its body.
// The Mars/Artemis template ships a pass-through vertex shader; the compat
// compositor supplies its own vertex stage.
std::string RemoveFunction(std::string s, const std::string &name) {
    const std::regex head("\\b(?:void|float[234]?|half[234]?|vec[234])\\s+" + name + "\\s*\\(");
    for (;;) {
        std::smatch m;
        if (!std::regex_search(s, m, head)) break;
        const size_t start = static_cast<size_t>(m.position());
        const size_t open = s.find('(', start);
        if (open == std::string::npos) break;
        const size_t close = Matching(s, open, '(', ')');
        if (close == std::string::npos) break;
        const size_t brace = s.find('{', close);
        if (brace == std::string::npos) break;
        const size_t end = Matching(s, brace, '{', '}');
        if (end == std::string::npos) break;
        s.erase(start, end - start + 1);
    }
    return s;
}

// Replace every `name(...)` call, optionally renaming it and appending extra
// arguments before the closing parenthesis. Parentheses are balanced.
std::string ReplaceCall(const std::string &src, const std::string &name,
                        const std::string &replacement, const std::string &extraArgs) {
    std::string out;
    size_t pos = 0;
    while (pos < src.size()) {
        const size_t at = src.find(name, pos);
        if (at == std::string::npos) { out += src.substr(pos); break; }
        // Require a non-identifier character before the name.
        if (at > 0) {
            const char prev = src[at - 1];
            if (std::isalnum(static_cast<unsigned char>(prev)) || prev == '_') {
                out += src.substr(pos, at - pos + 1);
                pos = at + 1;
                continue;
            }
        }
        size_t i = at + name.size();
        while (i < src.size() && std::isspace(static_cast<unsigned char>(src[i]))) ++i;
        if (i >= src.size() || src[i] != '(') {
            out += src.substr(pos, at - pos + 1);
            pos = at + 1;
            continue;
        }
        out += src.substr(pos, at - pos);
        out += replacement;
        // Copy the balanced argument list.
        size_t depth = 0;
        size_t j = i;
        for (; j < src.size(); ++j) {
            if (src[j] == '(') ++depth;
            else if (src[j] == ')') { --depth; if (depth == 0) break; }
        }
        if (j >= src.size()) { out += src.substr(at + name.size()); return out; }
        out += src.substr(i, j - i); // "(...args" without the closing paren
        if (!extraArgs.empty()) out += extraArgs;
        out += ')';
        pos = j + 1;
    }
    return out;
}

std::string ReplaceWord(const std::string &src, const std::string &word,
                        const std::string &replacement) {
    return std::regex_replace(src, std::regex("\\b" + word + "\\b"), replacement);
}

std::string Trim(std::string s) {
    const auto not_space = [](unsigned char c) { return !std::isspace(c); };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), not_space));
    s.erase(std::find_if(s.rbegin(), s.rend(), not_space).base(), s.end());
    return s;
}

// Split a parameter list on top-level commas.
std::vector<std::string> SplitParams(const std::string &list) {
    std::vector<std::string> out;
    std::string current;
    int depth = 0;
    for (const char c : list) {
        if (c == '(' || c == '[') ++depth;
        else if (c == ')' || c == ']') --depth;
        if (c == ',' && depth == 0) { out.push_back(Trim(current)); current.clear(); continue; }
        current += c;
    }
    if (!Trim(current).empty()) out.push_back(Trim(current));
    return out;
}

struct ParamInfo {
    std::string type;
    std::string name;
    std::string semantic;
    bool out = false;
};

ParamInfo ParseParam(const std::string &text) {
    ParamInfo p;
    std::string t = Trim(text);
    if (t.rfind("in out", 0) == 0) { p.out = true; t = Trim(t.substr(6)); }
    else if (t.rfind("inout", 0) == 0) { p.out = true; t = Trim(t.substr(5)); }
    else if (t.rfind("out", 0) == 0) { p.out = true; t = Trim(t.substr(3)); }
    else if (t.rfind("in", 0) == 0) { t = Trim(t.substr(2)); }
    const auto colon = t.find(':');
    if (colon != std::string::npos) {
        p.semantic = Trim(t.substr(colon + 1));
        t = Trim(t.substr(0, colon));
    }
    static const std::regex decl(R"(^([A-Za-z_][A-Za-z0-9_]*)\s+([A-Za-z_][A-Za-z0-9_]*)\s*(\[[0-9]+\])?$)");
    std::smatch m;
    if (std::regex_match(t, m, decl)) { p.type = m[1].str(); p.name = m[2].str(); }
    return p;
}

// Global parameter declarations become uniforms so the host can feed them from
// lyprop attributes (`float width;` -> `uniform float width;`).
std::string PromoteGlobalsToUniforms(const std::string &globals) {
    static const std::regex scalar(
        R"(^\s*(vec[234]|float|int|bool|mat[234])\s+([A-Za-z_][A-Za-z0-9_]*\s*(\[[0-9]+\])?)\s*;\s*$)");
    std::string out;
    size_t pos = 0;
    while (pos <= globals.size()) {
        const size_t eol = globals.find('\n', pos);
        const std::string line = globals.substr(pos, eol == std::string::npos
                                                          ? std::string::npos : eol - pos);
        const std::string trimmed = Trim(line);
        std::smatch m;
        const bool is_uniform_decl = std::regex_match(trimmed, m, scalar) &&
                                     trimmed.rfind("const ", 0) != 0 &&
                                     trimmed.rfind("uniform ", 0) != 0 &&
                                     trimmed.rfind("attribute ", 0) != 0 &&
                                     trimmed.rfind("varying ", 0) != 0;
        out += is_uniform_decl ? ("uniform " + trimmed + "\n") : (line + (eol == std::string::npos ? "" : "\n"));
        if (eol == std::string::npos) break;
        pos = eol + 1;
    }
    return out;
}

} // namespace

bool LooksLikeHlsl(const std::string &source) {
    return source.find("register(") != std::string::npos ||
           source.find(" register ") != std::string::npos ||
           source.find("sampler_state") != std::string::npos ||
           source.find("technique") != std::string::npos ||
           source.find("tex2D") != std::string::npos ||
           std::regex_search(source, std::regex(R"((?:float4|half4)\s+ps\s*\()")) ||
           std::regex_search(source, std::regex(R"(\bps\s*\([^)]*TEXCOORD)"));
}

std::string TranslateHlslToGlsl(const std::string &source) {
    std::string s = StripComments(source);

    // 1) Drop the technique/pass block: it only carries the D3D state the
    //    compositor already applies from the layer effect.
    if (const auto tech = s.find("technique"); tech != std::string::npos) s.erase(tech);

    // 2) Drop the pass-through vertex shader.
    s = RemoveFunction(s, "vs");

    // 3) sampler_state blocks: the sampler name is bound to a texture uniform.
    //    Artemis names them samplerFore/Back/Mask/User over textureFore/etc.
    s = std::regex_replace(s, std::regex(R"(\bsampler\s+\w+\s*=\s*sampler_state\s*\{[^}]*\}\s*;)"), "");
    for (const char *slot : {"Fore", "Back", "Mask", "User"}) {
        s = ReplaceWord(s, std::string("sampler") + slot, std::string("texture") + slot);
    }

    // 4) `texture name;` (and t# register variants) -> sampler2D uniforms.
    s = std::regex_replace(s, std::regex(R"(\btexture\s+(\w+)\s*:\s*register\s*\(\s*\w+\s*\)\s*;)"),
                           "uniform sampler2D $1;");
    s = std::regex_replace(s, std::regex(R"(\btexture\s+(\w+)\s*;)"), "uniform sampler2D $1;");
    s = std::regex_replace(s, std::regex(R"((\w+)\s+(\w+)\s*:\s*register\s*\(\s*\w+\s*\)\s*;)"),
                           "uniform $1 $2;");
    s = std::regex_replace(s, std::regex(R"(\s*:\s*register\s*\(\s*\w+\s*\))"), "");

    // 5) Type keywords (longest first so float4x4 wins over float4).
    s = ReplaceWord(s, "float4x4", "mat4");
    s = ReplaceWord(s, "float3x3", "mat3");
    s = ReplaceWord(s, "float2x2", "mat2");
    s = ReplaceWord(s, "float4", "vec4");
    s = ReplaceWord(s, "float3", "vec3");
    s = ReplaceWord(s, "float2", "vec2");
    s = ReplaceWord(s, "half4", "vec4");
    s = ReplaceWord(s, "half3", "vec3");
    s = ReplaceWord(s, "half2", "vec2");
    s = ReplaceWord(s, "half", "float");
    s = ReplaceWord(s, "fixed4", "vec4");
    s = ReplaceWord(s, "fixed3", "vec3");
    s = ReplaceWord(s, "fixed2", "vec2");
    s = ReplaceWord(s, "fixed", "float");

    // 6) Entry point: `void ps(float2 uv0 : TEXCOORD0, ..., out vec4 result : COLOR0)`
    //    becomes `void main()` with the varyings rebound and the colour output
    //    written to gl_FragColor.
    {
        static const std::regex head(R"(\b(?:void|vec4)\s+ps\s*\()");
        std::smatch m;
        if (std::regex_search(s, m, head)) {
            const size_t start = static_cast<size_t>(m.position());
            const size_t open = s.find('(', start);
            const size_t close = open == std::string::npos ? std::string::npos
                                                          : Matching(s, open, '(', ')');
            const size_t brace = close == std::string::npos ? std::string::npos : s.find('{', close);
            const size_t end = brace == std::string::npos ? std::string::npos
                                                         : Matching(s, brace, '{', '}');
            if (close != std::string::npos && end != std::string::npos) {
                const auto params = SplitParams(s.substr(open + 1, close - open - 1));
                std::string prologue;
                std::string epilogue;
                for (const auto &text : params) {
                    const ParamInfo p = ParseParam(text);
                    if (p.name.empty()) continue;
                    if (p.out) {
                        prologue += "    vec4 " + p.name + " = vec4(0.0);\n";
                        if (p.semantic.rfind("COLOR", 0) == 0 && epilogue.empty()) {
                            epilogue = "    gl_FragColor = " + p.name + ";\n";
                        }
                        continue;
                    }
                    if (p.semantic == "TEXCOORD0") {
                        prologue += "    vec2 " + p.name + " = resultCoord0;\n";
                    } else if (p.semantic == "TEXCOORD1") {
                        prologue += "    vec2 " + p.name + " = resultCoord1;\n";
                    } else if (p.type == "vec2" || p.type == "vec3" || p.type == "vec4") {
                        prologue += "    " + p.type + " " + p.name + " = " + p.type + "(0.0);\n";
                    }
                }
                std::string body = s.substr(brace + 1, end - brace - 1);
                std::string replacement = "void main() {\n" + prologue + body;
                if (!epilogue.empty()) replacement += epilogue;
                replacement += "}\n";
                s = s.substr(0, start) + replacement + s.substr(end + 1);
            }
        } else {
            s = std::regex_replace(s, std::regex(R"(\bps\s*\()"), "main(");
        }
    }

    // 7) Leftover D3D semantic annotations.
    s = std::regex_replace(
        s, std::regex(R"(\s*:\s*(?:POSITION|TEXCOORD[0-9]|COLOR[0-9]|NORMAL|BINORMAL|TANGENT)\b)"), "");

    // 8) Global effect parameters become uniforms.
    {
        const auto main_at = s.find("void main(");
        const std::string globals = s.substr(0, main_at == std::string::npos ? s.size() : main_at);
        const std::string rest = main_at == std::string::npos ? std::string() : s.substr(main_at);
        s = PromoteGlobalsToUniforms(globals) + rest;
    }

    // 9) Intrinsics.
    s = ReplaceCall(s, "tex2D", "texture2D", "");
    s = ReplaceCall(s, "saturate", "clamp", ", 0.0, 1.0");
    s = ReplaceCall(s, "lerp", "mix", "");
    s = ReplaceCall(s, "frac", "fract", "");
    s = ReplaceCall(s, "fmod", "mod", "");
    s = ReplaceCall(s, "atan2", "atan", "");

    // 10) `return expr;` -> `gl_FragColor = expr;` (ps had a vec4 return).
    s = std::regex_replace(s, std::regex(R"(\breturn\b)"), "gl_FragColor =");

    // 11) The compositor's vertex stage publishes the two texture coordinates
    //     the Artemis pixel shaders expect.
    if (s.find("resultCoord0") != std::string::npos && s.find("varying vec2 resultCoord0") == std::string::npos)
        s = "varying vec2 resultCoord0;\n" + s;
    if (s.find("resultCoord1") != std::string::npos && s.find("varying vec2 resultCoord1") == std::string::npos)
        s = "varying vec2 resultCoord1;\n" + s;

    return s;
}

} // namespace artc
