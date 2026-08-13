#include "session_manager.h"

#include <fstream>
#include <filesystem>

namespace fs = std::filesystem;

namespace Session {

static const char* kPath = "tequs_session.json";

static std::string Escape(const std::string& s) {
    std::string out;
    for (char c : s) {
        if (c == '\\' || c == '"') out += '\\';
        out += c;
    }
    return out;
}

static std::string Unescape(const std::string& s) {
    std::string out;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) { out += s[++i]; continue; }
        out += s[i];
    }
    return out;
}

static std::string ReadValue(const std::string& json, const char* key) {
    const std::string needle = std::string("\"") + key + "\":\"";
    const size_t pos = json.find(needle);
    if (pos == std::string::npos) return {};
    const size_t start = pos + needle.size();
    const size_t end = json.find('"', start);
    if (end == std::string::npos) return {};
    return Unescape(json.substr(start, end - start));
}

bool Load(SavedSession& out) {
    out = {};
    if (!fs::exists(kPath)) return false;

    std::ifstream file(kPath);
    if (!file.good()) return false;

    const std::string json((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    const std::string mode = ReadValue(json, "mode");
    out.remember = json.find("\"remember\":true") != std::string::npos;
    out.displayName = ReadValue(json, "displayName");

    if (mode == "guest") out.mode = Mode::Guest;
    else if (mode == "premium") out.mode = Mode::Premium;
    else return false;

    return out.remember;
}

static void WriteFile(Mode mode, bool remember, const std::string& displayName) {
    std::ofstream file(kPath, std::ios::trunc);
    if (!file.good()) return;

    const char* modeStr = mode == Mode::Guest ? "guest" : "premium";
    file << "{\"mode\":\"" << modeStr << "\",\"remember\":" << (remember ? "true" : "false")
         << ",\"displayName\":\"" << Escape(displayName) << "\"}";
}

void SaveGuest(bool remember) {
    WriteFile(Mode::Guest, remember, "Guest");
}

void SavePremium(const std::string& displayName, bool remember) {
    WriteFile(Mode::Premium, remember, displayName.empty() ? "Premium User" : displayName);
}

void Clear() {
    std::remove(kPath);
}

const char* ModeLabel(Mode mode) {
    switch (mode) {
    case Mode::Guest: return "Guest";
    case Mode::Premium: return "Premium";
    default: return "Signed Out";
    }
}

} // namespace Session
