#pragma once

#include "audio/audio.h"
#include <cstdint>
#include <functional>
#include <map>
#include <string>

namespace artc {

// Script channels and envelopes belong to the engine, independent of the
// output API. A replaced BGM may keep playing while its successor fades in.
class AudioChannels {
public:
    explicit AudioChannels(Audio& output) : output_(output) {}
    // Per-channel volume factor from the script's system variables
    // (s.bgmvol / s.sevol / s.segain.<id>). The engine installs it; voices are
    // re-scaled on every update, so a config slider change takes effect on the
    // sound that is already playing (the original applies the manager volume
    // at output time the same way).
    void SetScaleProvider(std::function<float(const std::string&)> f) {
        scale_provider_ = std::move(f);
    }
    bool Play(const std::string& channel, const std::string& file, bool loop,
              int gain, int time_ms, double now_ms, bool crossfade = false);
    void Stop(const std::string& channel, int time_ms, double now_ms);
    void Fade(const std::string& channel, int gain, int time_ms, double now_ms);
    void Pan(const std::string& channel, int pan, int time_ms, double now_ms);
    bool IsPlaying(const std::string& channel) const;
    // Headless determinism: once enabled, a non-looping voice is considered
    // playing until its decoded duration has elapsed on the game clock that is
    // passed to Update(), instead of the backend's wall-clock playhead. The
    // engine turns this on for ARTC_FIXED_CLOCK runs so a [wait se=] ending
    // near a captured frame cannot shift the script by one frame between two
    // runs of the same session (HANDOFF-9 save0003@3600).
    void SetDeterministicClock(bool on) { deterministic_clock_ = on; }
    // Audible state of the live channels (for the save checkpoint): the file,
    // loop flag and current gain/pan targets. The original keeps the same tags
    // in its save object and replays them on load.
    struct VoiceState {
        std::string channel, file;
        bool loop = false;
        int gain = 1000, pan = 0;
    };
    std::vector<VoiceState> Snapshot() const;
    // True once the channel has been used at least once — the original's
    // channel table, which [setonsoundfinish] requires before arming.
    bool HasChannel(const std::string& channel) const { return known_.count(channel) != 0; }
    // Diagnostic/test hook: emulate the backend reaching end-of-stream for the
    // channel's current voice (no explicit-stop bookkeeping). The engine's
    // per-frame poll then observes IsPlaying()==false and runs the registered
    // setonsoundfinish, exactly like the original's CSoundPlayer::Update EOF
    // path; an explicit Stop suppresses that callback instead.
    void FinishChannel(const std::string& channel);
    void Update(double now_ms);
    // Drop all channel state (the [alldelete] tag): stop nothing at the output
    // — the caller does Audio::StopAll — and forget voices/current files so
    // the next play starts from a clean slate.
    void Reset();

private:
    struct Ramp {
        double start = 0, duration = 0;
        float from = 0, to = 0;
        float At(double now) const;
        bool Done(double now) const { return now >= start + duration; }
    };
    struct Voice {
        std::string channel;
        std::string file;
        bool loop = false;
        Ramp gain, pan;
        int last_gain = -1, last_pan = 2001;
        bool stopping = false;
        double start_ms = 0;
        double duration_ms = -1;  // decoded length; -1 = unknown / looping
    };
    float ScaleFor(const std::string& channel) const;
    Audio& output_;
    std::function<float(const std::string&)> scale_provider_;
    uint64_t serial_ = 0;
    double now_ms_ = 0;
    bool deterministic_clock_ = false;
    std::map<std::string, Voice> voices_;
    std::map<std::string, bool> known_;
    std::map<std::string, std::string> current_;
};

} // namespace artc
