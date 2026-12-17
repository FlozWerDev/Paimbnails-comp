#pragma once

// data model for the mashup studio: layered audio clips mixed together by ffmpeg.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace paimon::menumusic {

struct MashupClip {
    std::string id;
    std::string sourcePath;
    std::string title;

    int offsetMs = 0;          // timeline position
    int sourceDurationMs = 0;  // total source length (0 = not probed yet)
    int trimStartMs = 0;       // start inside the source
    int lengthMs = 0;          // used length from trimStartMs (0 = rest of source)

    float volume = 1.0f;         // 0..2
    float pan = 0.0f;            // -1..1
    int fadeInMs = 0;
    int fadeOutMs = 0;
    float speed = 1.0f;          // 0.5..2.0
    float pitchSemitones = 0.f;  // -12..12

    float bassDb = 0.f;          // -12..12
    float trebleDb = 0.f;        // -12..12
    int echoMs = 0;              // 0 = off
    bool reverb = false;
    int lowPassHz = 0;           // 0 = off
    int highPassHz = 0;          // 0 = off

    bool muted = false;
    bool solo = false;
};

struct MashupProject {
    std::string name = "My Mashup";
    std::vector<MashupClip> clips;
    float masterVolume = 1.0f;
    bool normalize = false;
};

inline constexpr int kMashupMinClipMs = 100;
inline constexpr int kMashupMaxTimelineMs = 30 * 60 * 1000;
inline constexpr float kMashupMinSpeed = 0.5f;
inline constexpr float kMashupMaxSpeed = 2.0f;

inline void clampMashupClip(MashupClip& clip) {
    clip.offsetMs = std::clamp(clip.offsetMs, 0, kMashupMaxTimelineMs);
    clip.sourceDurationMs = std::max(0, clip.sourceDurationMs);
    clip.trimStartMs = std::max(0, clip.trimStartMs);
    if (clip.sourceDurationMs > 0 && clip.trimStartMs > clip.sourceDurationMs - kMashupMinClipMs) {
        clip.trimStartMs = std::max(0, clip.sourceDurationMs - kMashupMinClipMs);
    }
    clip.lengthMs = std::max(0, clip.lengthMs);
    if (clip.sourceDurationMs > 0 && clip.lengthMs > 0) {
        clip.lengthMs = std::min(clip.lengthMs, std::max(kMashupMinClipMs, clip.sourceDurationMs - clip.trimStartMs));
    }
    clip.volume = std::clamp(clip.volume, 0.0f, 2.0f);
    clip.pan = std::clamp(clip.pan, -1.0f, 1.0f);
    clip.fadeInMs = std::clamp(clip.fadeInMs, 0, 60 * 1000);
    clip.fadeOutMs = std::clamp(clip.fadeOutMs, 0, 60 * 1000);
    clip.speed = std::clamp(clip.speed, kMashupMinSpeed, kMashupMaxSpeed);
    clip.pitchSemitones = std::clamp(clip.pitchSemitones, -12.0f, 12.0f);
    clip.bassDb = std::clamp(clip.bassDb, -12.0f, 12.0f);
    clip.trebleDb = std::clamp(clip.trebleDb, -12.0f, 12.0f);
    clip.echoMs = std::clamp(clip.echoMs, 0, 1000);
    clip.lowPassHz = clip.lowPassHz <= 0 ? 0 : std::clamp(clip.lowPassHz, 200, 20000);
    clip.highPassHz = clip.highPassHz <= 0 ? 0 : std::clamp(clip.highPassHz, 20, 20000);
}

inline void clampMashupProject(MashupProject& project) {
    project.masterVolume = std::clamp(project.masterVolume, 0.0f, 2.0f);
    for (auto& clip : project.clips) clampMashupClip(clip);
}

inline int mashupClipLengthMs(MashupClip const& clip) {
    if (clip.lengthMs > 0) return clip.lengthMs;
    if (clip.sourceDurationMs > clip.trimStartMs) return clip.sourceDurationMs - clip.trimStartMs;
    return 0;
}

inline double mashupClipEffectiveDurationMs(MashupClip const& clip) {
    double const speed = std::clamp(static_cast<double>(clip.speed), 0.25, 4.0);
    return static_cast<double>(std::max(0, mashupClipLengthMs(clip))) / speed;
}

inline bool mashupProjectHasSolo(MashupProject const& project) {
    for (auto const& clip : project.clips) {
        if (clip.solo) return true;
    }
    return false;
}

inline bool mashupClipAudible(MashupClip const& clip, MashupProject const& project) {
    if (clip.muted || clip.sourcePath.empty()) return false;
    if (mashupProjectHasSolo(project) && !clip.solo) return false;
    return mashupClipEffectiveDurationMs(clip) > 0.5;
}

inline double mashupClipEndMs(MashupClip const& clip) {
    return static_cast<double>(std::max(0, clip.offsetMs)) + mashupClipEffectiveDurationMs(clip);
}

inline double mashupProjectDurationMs(MashupProject const& project) {
    double endMs = 0.0;
    for (auto const& clip : project.clips) {
        if (!mashupClipAudible(clip, project)) continue;
        endMs = std::max(endMs, mashupClipEndMs(clip));
    }
    return endMs;
}

inline int mashupActiveClipCount(MashupProject const& project) {
    int count = 0;
    for (auto const& clip : project.clips) {
        if (mashupClipAudible(clip, project)) ++count;
    }
    return count;
}

} // namespace paimon::menumusic
