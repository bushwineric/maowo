#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <ctime>
#include <string>
#include <vector>

namespace maowo {

enum class Style { Original, Cartoon, Realistic };

inline Style styleForSkin(const std::string& id) {
    if (id == "builtin:maowo-realistic") return Style::Realistic;
    if (id == "builtin:maowo-cartoon") return Style::Cartoon;
    return Style::Original;
}

struct Companion {
    struct Pose {
        float eyelids = 0, pitch = 0, headOffset = 0, squash = 0, ears = 0;
        float pawLift = 0, tongue = 0, stretch = 0;
    } pose;
    bool pointerNearFace = false;
    bool moving() const { return gesture_ != Gesture::None || typingCue_ > 0; }
    bool stretchingPending() const { return stretchPending_; }
    void requestStretch() { stretchPending_ = true; }

    template<class Random>
    void step(float dt, Style style, bool poseAllowed, bool idling, double keyTime, Random random) {
        const bool nearFace = pointerNearFace && poseAllowed && idling;
        const bool reachedFace = nearFace && !wasNearFace_;
        wasNearFace_ = nearFace;
        sniffCooldown_ = std::max(0.0f, sniffCooldown_ - dt);
        if (keyTime > lastKeyTime_) {
            if (style != Style::Original && poseAllowed && lastKeyTime_ > 0 && keyTime - lastKeyTime_ > 5)
                typingCue_ = 0.35f;
            lastKeyTime_ = keyTime;
        }
        if (!poseAllowed) typingCue_ = 0;
        pose = {};
        if (!poseAllowed || (!idling && gesture_ != Gesture::Stretch) ||
            (style == Style::Original && gesture_ != Gesture::Stretch)) {
            if (gesture_ != Gesture::None) idleDelay_ = 5 + 5 * random();
            if (!idling) idleDelay_ = std::max(idleDelay_, 3.0f);
            gesture_ = Gesture::None;
        }
        if (poseAllowed && stretchPending_) {
            stretchPending_ = false;
            gesture_ = Gesture::Stretch;
            elapsed_ = 0;
        } else if (style == Style::Realistic && poseAllowed && idling && reachedFace && sniffCooldown_ == 0) {
            gesture_ = Gesture::Sniff;
            elapsed_ = 0;
            sniffCooldown_ = 8;
        } else if (gesture_ == Gesture::None && style != Style::Original && poseAllowed && idling) {
            idleDelay_ -= dt;
            if (idleDelay_ <= 0) {
                std::array<Gesture, 3> choices{};
                int count = 0;
                for (const auto choice : {Gesture::Blink, Gesture::Ears, Gesture::Groom})
                    if (choice != lastIdleGesture_) choices[count++] = choice;
                gesture_ = choices[std::min(count - 1, (int)(random() * count))];
                lastIdleGesture_ = gesture_;
                elapsed_ = 0;
                idleDelay_ = 5 + 9 * random();
            }
        }
        if (gesture_ != Gesture::None) samplePose(dt, style);
        if (typingCue_ > 0) {
            pose.pitch -= 0.14f * std::sin((1 - typingCue_ / 0.35f) * pi);
            typingCue_ = std::max(0.0f, typingCue_ - dt);
        }
    }

private:
    enum class Gesture { None, Blink, Ears, Groom, Sniff, Stretch };
    static constexpr float pi = 3.14159265358979323846f;
    Gesture gesture_ = Gesture::None;
    Gesture lastIdleGesture_ = Gesture::None;
    float elapsed_ = 0, idleDelay_ = 6, sniffCooldown_ = 0, typingCue_ = 0;
    bool wasNearFace_ = false, stretchPending_ = false;
    double lastKeyTime_ = 0;

    void samplePose(float dt, Style style) {
        const bool realistic = style == Style::Realistic;
        const bool blink = gesture_ == Gesture::Blink;
        const float duration = blink ? (realistic ? 1.18f : 0.56f)
            : gesture_ == Gesture::Ears ? 0.6f
            : gesture_ == Gesture::Groom ? 1.85f
            : gesture_ == Gesture::Sniff ? 1.45f : 1.7f;
        elapsed_ += dt;
        if (elapsed_ >= duration) { gesture_ = Gesture::None; return; }
        const float phase = elapsed_ / duration;
        const float pulse = std::sin(phase * pi);
        const float swell = pulse * pulse;
        const float strength = realistic ? 0.65f : 1.0f;
        switch (gesture_) {
            case Gesture::Blink:
                pose.eyelids = std::min(1.0f, pulse * 1.22f);
                break;
            case Gesture::Ears:
                pose.ears = std::sin(phase * pi * 5) * pulse * strength * 0.36f;
                pose.pitch = -0.06f * swell * strength;
                break;
            case Gesture::Groom:
                pose.pawLift = std::min(1.0f, pulse * 1.25f);
                pose.pitch = 0.32f * strength * swell;
                pose.headOffset = 6 * strength * swell;
                pose.eyelids = 0.48f * swell;
                if (phase > 0.30f && phase < 0.73f)
                    pose.tongue = std::max(0.0f, std::sin((phase - 0.30f) * 15 * pi)) * swell;
                break;
            case Gesture::Sniff:
                pose.headOffset = (6 + 2 * std::sin(phase * pi * 7)) * swell;
                pose.pitch = 0.30f * swell;
                pose.ears = 0.1f * swell;
                pose.eyelids = 0.45f * swell;
                break;
            case Gesture::Stretch:
                pose.stretch = swell;
                pose.squash = -0.16f * swell;
                pose.headOffset = 11 * swell;
                pose.pitch = 0.27f * swell;
                break;
            case Gesture::None: break;
        }
    }
};

inline constexpr int rotationIntervals[] = {15, 30, 60, 120};

inline int normalizedRotationInterval(int minutes) {
    for (const int interval : rotationIntervals) if (minutes == interval) return minutes;
    return 30;
}

inline bool listed(const std::string& ids, const std::string& id) {
    return ("," + ids + ",").find("," + id + ",") != std::string::npos;
}

inline std::string toggleListed(std::string ids, const std::string& id) {
    std::string list = "," + ids + ",";
    const auto pos = list.find("," + id + ",");
    if (pos == std::string::npos) return ids.empty() ? id : ids + "," + id;
    list.erase(pos + 1, id.size() + 1);
    return list.size() <= 1 ? "" : list.substr(1, list.size() - 2);
}

inline std::string renameListed(std::string ids, const std::string& oldID, const std::string& newID) {
    if (oldID == newID || !listed(ids, oldID)) return ids;
    ids = toggleListed(ids, oldID);
    return listed(ids, newID) ? ids : toggleListed(ids, newID);
}

inline std::string nextRotation(const std::vector<std::string>& available, const std::string& ids,
                                const std::string& current) {
    std::string first;
    bool afterCurrent = false;
    for (const auto& id : available) {
        if (!listed(ids, id)) continue;
        if (first.empty()) first = id;
        if (afterCurrent) return id;
        afterCurrent = id == current;
    }
    return first;
}

struct FocusSession {
    std::time_t end = 0;
    bool active() const { return end != 0; }
    void start(std::time_t now, int minutes) { end = now + minutes * 60; }
    int remaining(std::time_t now) const { return active() ? std::max(0, (int)(end - now)) : 0; }
    bool shouldFinish(std::time_t now) const { return active() && now >= end; }
    void stop() { end = 0; }
};

} // namespace maowo
