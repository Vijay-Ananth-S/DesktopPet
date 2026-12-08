#pragma once

// AppConfig.h
// ------------
// Compile-time defaults shared by the whole application. Keeping them in one
// place means a single edit changes behaviour everywhere, and later phases
// (SettingsManager in Phase 4) can override them with user preferences.

#include <chrono>

namespace desktoppet::config {

using namespace std::chrono_literals;

inline constexpr const char* kAppName = "DesktopPet";
inline constexpr const char* kOrganization = "DesktopPet";

// Character rotation
inline constexpr std::chrono::milliseconds kRotationInterval = 5min;
inline constexpr std::chrono::milliseconds kRotationCheckPeriod = 1s;
inline constexpr std::chrono::milliseconds kFadeOutDuration = 400ms;
inline constexpr std::chrono::milliseconds kFadeInDuration = 400ms;

// Pet window size in logical pixels (Qt scales this for high-DPI screens).
inline constexpr int kPetWidth = 170;
inline constexpr int kPetHeight = 230;  // extra headroom for jumps, hearts and "z"s

// Animation frame rates. Low rates keep CPU usage tiny; the fade runs faster
// only for the half-second it is visible.
inline constexpr int kAwakeFps = 20;
inline constexpr int kSleepFps = 8;
inline constexpr int kFadeFps = 40;

}  // namespace desktoppet::config
