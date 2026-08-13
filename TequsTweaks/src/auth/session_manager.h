#pragma once

#include <string>

namespace Session {

enum class Mode {
    None,
    Guest,
    Premium
};

struct SavedSession {
    Mode mode = Mode::None;
    bool remember = false;
    std::string displayName;
};

bool Load(SavedSession& out);
void SaveGuest(bool remember);
void SavePremium(const std::string& displayName, bool remember);
void Clear();

const char* ModeLabel(Mode mode);

} // namespace Session
