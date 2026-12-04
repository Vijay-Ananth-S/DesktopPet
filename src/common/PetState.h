#pragma once

// PetState.h
// ----------
// The behavioural state of the pet. This is deliberately a plain enum with no
// Qt dependency so that both GUI code and unit-tested logic can use it.
//
// IMPORTANT: "Sleeping" is purely a cosmetic state of the animal. It never
// touches Windows power management (sleep, hibernate, shutdown).

#include <string_view>

namespace desktoppet {

enum class PetState {
    Awake,     // idle animation, blinking, eyes follow the cursor
    Sleeping,  // eyes closed, slow breathing, floating "z"s, no eye tracking
};

constexpr std::string_view toString(PetState state)
{
    switch (state) {
    case PetState::Awake: return "awake";
    case PetState::Sleeping: return "sleeping";
    }
    return "unknown";
}

constexpr PetState toggled(PetState state)
{
    return state == PetState::Awake ? PetState::Sleeping : PetState::Awake;
}

}  // namespace desktoppet
