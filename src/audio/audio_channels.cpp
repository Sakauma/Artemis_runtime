#include "audio/audio_channels.h"
#include <algorithm>
#include <cmath>

namespace artc {

float AudioChannels::Ramp::At(double now) const {
    const double t = duration <= 0 ? 1 : std::clamp((now - start) / duration, 0.0, 1.0);
    return from + (to - from) * static_cast<float>(t);
}

bool AudioChannels::Play(const std::string& channel, const std::string& file,
                         bool loop, int gain, int time, double now, bool crossfade) {
    Update(now);
    gain = std::clamp(gain, 0, 1000);
    time = std::max(time, 0);
    const std::string key = "track:" + std::to_string(++serial_);
    // Retain the current track if opening its replacement fails.
    known_[channel] = true;
    const int initial = static_cast<int>(std::lround(gain * ScaleFor(channel)));
    if (!output_.Play(key, file, loop, time > 0 ? 0 : initial)) return false;
    Stop(channel, crossfade ? time : 0, now);
    Voice v;
    v.channel = channel;
    v.file = file;
    v.loop = loop;
    v.start_ms = now;
    v.duration_ms = loop ? -1 : output_.DurationMs(key);
    v.gain = {now, double(time), float(time > 0 ? 0 : gain), float(gain)};
    voices_[key] = v;
    current_[channel] = key;
    Update(now);
    return true;
}

void AudioChannels::Stop(const std::string& channel, int time, double now) {
    // Include retiring tracks so a stop during a second crossfade cannot
    // leave an older BGM audible in the background.
    for (auto it = voices_.begin(); it != voices_.end();) {
        auto& v = it->second;
        if (v.channel != channel) { ++it; continue; }
        if (time <= 0) {
            output_.Stop(it->first);
            it = voices_.erase(it);
        } else {
            v.gain = {now, double(time), v.gain.At(now), 0};
            v.stopping = true;
            ++it;
        }
    }
    if (time <= 0) current_.erase(channel);
}

void AudioChannels::Fade(const std::string& channel, int gain, int time, double now) {
    const auto c = current_.find(channel);
    if (c == current_.end()) return;
    auto v = voices_.find(c->second);
    if (v == voices_.end() || v->second.stopping) return;
    auto& ramp = v->second.gain;
    ramp = {now, double(std::max(time, 0)), ramp.At(now), float(std::clamp(gain, 0, 1000))};
    Update(now);
}

void AudioChannels::Pan(const std::string& channel, int pan, int time, double now) {
    const auto c = current_.find(channel);
    if (c == current_.end()) return;
    auto v = voices_.find(c->second);
    if (v == voices_.end()) return;
    auto& ramp = v->second.pan;
    ramp = {now, double(std::max(time, 0)), ramp.At(now), float(std::clamp(pan, -1000, 1000))};
    Update(now);
}

bool AudioChannels::IsPlaying(const std::string& channel) const {
    const auto it = current_.find(channel);
    if (it == current_.end()) return false;
    if (deterministic_clock_) {
        const auto voice = voices_.find(it->second);
        if (voice != voices_.end()) {
            const Voice& v = voice->second;
            if (v.loop) return true;
            if (v.duration_ms >= 0)
                return now_ms_ < v.start_ms + v.duration_ms;
        }
    }
    return output_.IsPlaying(it->second);
}

void AudioChannels::FinishChannel(const std::string& channel) {
    const auto c = current_.find(channel);
    if (c == current_.end()) return;
    const std::string voice = c->second;
    output_.Stop(voice);
    voices_.erase(voice);
    current_.erase(c);
}

std::vector<AudioChannels::VoiceState> AudioChannels::Snapshot() const {
    std::vector<VoiceState> out;
    for (const auto &c : current_) {
        const auto v = voices_.find(c.second);
        if (v == voices_.end() || v->second.stopping || v->second.file.empty())
            continue;
        VoiceState st;
        st.channel = c.first;
        st.file = v->second.file;
        st.loop = v->second.loop;
        st.gain = static_cast<int>(std::lround(v->second.gain.to));
        st.pan = static_cast<int>(std::lround(v->second.pan.to));
        out.push_back(std::move(st));
    }
    return out;
}

void AudioChannels::Update(double now) {
    now_ms_ = now;
    for (auto it = voices_.begin(); it != voices_.end();) {
        auto& v = it->second;
        bool finished;
        if (deterministic_clock_ && v.duration_ms >= 0)
            finished = now >= v.start_ms + v.duration_ms;
        else
            finished = !output_.IsPlaying(it->first);
        if ((v.stopping && v.gain.Done(now)) || finished) {
            output_.Stop(it->first); // retire system renderer and decoded data
            const auto c = current_.find(v.channel);
            if (c != current_.end() && c->second == it->first) current_.erase(c);
            it = voices_.erase(it);
            continue;
        }
        const int gain = static_cast<int>(
            std::lround(v.gain.At(now) * ScaleFor(v.channel)));
        const int pan = static_cast<int>(std::lround(v.pan.At(now)));
        if (gain != v.last_gain) { output_.SetVolume(it->first, gain); v.last_gain = gain; }
        if (pan != v.last_pan) { output_.SetPan(it->first, pan); v.last_pan = pan; }
        ++it;
    }
}

float AudioChannels::ScaleFor(const std::string& channel) const {
    if (!scale_provider_) return 1.0f;
    const float s = scale_provider_(channel);
    return std::isfinite(s) ? std::clamp(s, 0.0f, 2.0f) : 1.0f;
}

void AudioChannels::Reset() {
    voices_.clear();
    current_.clear();
}

} // namespace artc
