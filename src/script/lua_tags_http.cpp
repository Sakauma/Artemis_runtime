// lua_tags_http.cpp — [httpget]/[httppost] (HENPRI.exe handler 0x1400ea700).
//
// The original handler only starts an asynchronous request: it sets the
// interpreter wait state (8), clears s.http.cancel, hands the tag to the
// CHttpActor and returns. One request may be in flight at a time; a second
// one is dropped silently. Results are written to the script variables named
// by varname_code / varname_data (not to fixed s.http.* variables). The
// cancel flag closes the request without writing a result; it is cleared by
// the next request, not by the cancel itself. This title's text is
// Shift-JIS-era Japanese, so the failure message matches the original.
#include "script/lua_engine.h"
#include "log/logger.h"

#include <cstdlib>
#include <mutex>
#include <string>

namespace artc {
namespace {
// 0x140370b18: written to varname_data when the transfer fails (-2).
const char kHttpCommError[] = "サーバとの通信に失敗しました";
} // namespace

bool LuaEngine::TagHttp(const std::string &tag, TagAttrs &m) {
    const bool post = tag == "httppost";
    // The actor owns one socket slot: an in-flight request swallows the tag.
    if (http_inflight_) return true;
    HttpRequest req;
    req.post = post;
    req.url = m.count("url") ? m["url"] : "";
    if (req.url.empty()) {
        Log(kLogError, "http: url attribute missing");
        return true;
    }
    for (int i = 0;; ++i) {
        const std::string k = "header_key" + std::to_string(i);
        const std::string v = "header_value" + std::to_string(i);
        if (!m.count(k)) break;
        if (!m.count(v)) {
            Log(kLogError, "http: " + k + " without " + v);
            return true;
        }
        req.headers.emplace_back(m[k], m[v]);
    }
    for (int i = 0;; ++i) {
        const std::string k = "key" + std::to_string(i);
        const std::string v = "value" + std::to_string(i);
        const std::string f = "file" + std::to_string(i);
        if (!m.count(k) && !m.count(f)) break;
        if (m.count(k)) {
            if (!m.count(v)) {
                Log(kLogError, "http: " + k + " without " + v);
                return true;
            }
            req.fields.emplace_back(m[k], m[v]);
        }
        if (m.count(f))
            req.files.emplace_back(m.count(k) ? m[k] : std::string("file"), m[f]);
    }
    if (!post && (!req.fields.empty() || !req.files.empty()))
        Log(kLogWarn, "httpget: form attributes are ignored for GET");
    req.code_var = m.count("varname_code") ? m["varname_code"] : "";
    req.data_var = m.count("varname_data") ? m["varname_data"] : "";
    // The script writes s.http.cancel through the var tag, i.e. into the
    // variable bank; the original clears the same bank entry on the next
    // request. Clear both spellings our engine recognises.
    vars_["s.http.cancel"] = "0";
    sysvals_["http.cancel"] = "0";
    const uint64_t id = ++http_serial_;
    http_inflight_ = id;
    http_code_var_ = req.code_var;
    http_data_var_ = req.data_var;
    SetWaiting(true);
    if (http_handler_) {
        http_handler_(req, [this, id](HttpResult result) {
            std::lock_guard<std::mutex> lock(http_mutex_);
            http_ready_.push_back(HttpPending{id, std::move(result)});
        });
    } else {
        // No host transport: report the original's communication failure so
        // the script's error branch runs instead of hanging on a wait.
        HttpResult fail;
        fail.code = -2;
        fail.data = std::string(kHttpCommError) + " (0,0)";
        {
            std::lock_guard<std::mutex> lock(http_mutex_);
            http_ready_.push_back(HttpPending{id, std::move(fail)});
        }
        Log(kLogWarn, "http: no host network handler; reporting -2");
    }
    return true;
}

void LuaEngine::DrainHttp() {
    if (!http_inflight_) return;
    // The original checks the cancel flag before polling, every frame.
    // Scripts write it as s.http.cancel (the variable bank); accept the
    // sysvals spelling too for host-side callers.
    auto cancel_flag = [this]() -> std::string {
        const auto it = vars_.find("s.http.cancel");
        if (it != vars_.end()) return it->second;
        const auto sv = sysvals_.find("http.cancel");
        return sv == sysvals_.end() ? std::string() : sv->second;
    };
    if (cancel_flag() == "1") {
        http_inflight_ = 0;
        {
            std::lock_guard<std::mutex> lock(http_mutex_);
            http_ready_.clear();
        }
        SetWaiting(false);
        return;
    }
    std::vector<HttpPending> ready;
    {
        std::lock_guard<std::mutex> lock(http_mutex_);
        ready.swap(http_ready_);
    }
    for (const auto &pending : ready) {
        if (pending.id != http_inflight_) continue;   // stale/cancelled
        http_inflight_ = 0;
        // varname_* name the destination variables; absent means "do not
        // write", not "write to s.http.*".
        if (!http_code_var_.empty())
            vars_[http_code_var_] = std::to_string(pending.result.code);
        if (!http_data_var_.empty()) vars_[http_data_var_] = pending.result.data;
        http_code_var_.clear();
        http_data_var_.clear();
        SetWaiting(false);
        return;
    }
}

} // namespace artc
