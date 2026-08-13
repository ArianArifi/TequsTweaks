#include "tweak_state.h"

#include <fstream>
#include <filesystem>

namespace fs = std::filesystem;

namespace TweakState {

static const char* kPath = "tequs_tweaks_state.json";
static constexpr int kVersion = 2;

static std::string Escape(const std::string& s) {
    std::string o;
    for (char c : s) {
        if (c == '\\' || c == '"') o += '\\';
        o += c;
    }
    return o;
}

void Load(std::unordered_map<std::string, bool>& states) {
    states.clear();
    if (!fs::exists(kPath)) return;

    std::ifstream f(kPath);
    if (!f.good()) return;

    std::string json((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());

    // Drop legacy/unversioned files that synced from Windows registry via Hone.
    const size_t verKey = json.find("\"__version\"");
    if (verKey == std::string::npos) {
        f.close();
        std::remove(kPath);
        return;
    }

    size_t pos = 0;
    while ((pos = json.find('"', pos)) != std::string::npos) {
        const size_t keyStart = pos + 1;
        const size_t keyEnd = json.find('"', keyStart);
        if (keyEnd == std::string::npos) break;
        const std::string key = json.substr(keyStart, keyEnd - keyStart);
        if (key == "__version") {
            pos = keyEnd + 1;
            continue;
        }
        const size_t valPos = json.find(':', keyEnd);
        if (valPos == std::string::npos) break;
        const size_t truePos = json.find("true", valPos);
        const size_t falsePos = json.find("false", valPos);
        const bool val = truePos != std::string::npos &&
            (falsePos == std::string::npos || truePos < falsePos);
        states[key] = val;
        pos = keyEnd + 1;
    }
}

void Save(const std::string& id, bool enabled) {
    std::unordered_map<std::string, bool> states;
    Load(states);
    states[id] = enabled;

    std::ofstream f(kPath, std::ios::trunc);
    if (!f.good()) return;
    f << "{\"__version\":" << kVersion;
    for (const auto& [k, v] : states) {
        f << ",\"" << Escape(k) << "\":" << (v ? "true" : "false");
    }
    f << "}";
}

bool IsEnabled(const std::string& id) {
    std::unordered_map<std::string, bool> states;
    Load(states);
    const auto it = states.find(id);
    return it != states.end() && it->second;
}

void ClearAll() {
    std::remove(kPath);
}

} // namespace TweakState
