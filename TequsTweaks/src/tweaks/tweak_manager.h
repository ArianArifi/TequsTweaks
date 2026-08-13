#pragma once

#include <string>
#include <vector>
#include <functional>

enum class TweakGroup {
    FpsLatency,
    NetworkPing,
    QualityOfLife,
    PrivacySecurity,
    BoostUp,
    Preset
};

enum class TweakResult {
    Success,
    Failed,
    NeedsAdmin,
    Cancelled,
    PremiumRequired
};

struct Tweak {
    std::string id;
    std::string name;
    std::string description;
    std::string tag;
    TweakGroup group = TweakGroup::FpsLatency;
    bool premium = false;
    bool risky = false;
    bool updated = false;
    std::string riskWarning;
    bool applied = false;
    bool actionOnly = false; // one-shot tools (boost-up), not toggles
    std::function<TweakResult(bool enable)> apply;
    std::function<bool()> checkStatus;
};

class TweakManager {
public:
    TweakManager();

    const std::vector<Tweak>& GetTweaks() const { return tweaks_; }
    std::vector<Tweak>& GetTweaksMutable() { return tweaks_; }
    std::vector<const Tweak*> GetByGroup(TweakGroup group) const;
    std::vector<const Tweak*> GetPresets() const;

    Tweak* FindMutable(const std::string& id);
    TweakResult ApplyTweak(const std::string& id, bool enable, bool hasPremium);
    void LoadSavedStates();
    void RefreshAllStatus();
    int CountActive() const;
    int CountTotal(bool premium) const;

private:
    void RegisterTweaks();
    void Add(Tweak tweak);

    std::vector<Tweak> tweaks_;
};

const char* TweakGroupLabel(TweakGroup group);
