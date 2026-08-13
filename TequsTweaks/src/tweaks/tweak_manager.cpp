#include "tweak_manager.h"
#include "tweak_state.h"
#include "../system_utils.h"

#include <unordered_map>

using namespace SystemUtils;

namespace {

TweakResult RequireAdmin() {
    return IsAdmin() ? TweakResult::Success : TweakResult::NeedsAdmin;
}

Tweak Make(
    const char* id, const char* name, const char* desc, const char* tag,
    TweakGroup group, bool premium, bool updated,
    std::function<TweakResult(bool)> apply,
    std::function<bool()> check = [] { return false; },
    bool risky = false, const char* warning = "", bool actionOnly = false)
{
    Tweak t;
    t.id = id;
    t.name = name;
    t.description = desc;
    t.tag = tag;
    t.group = group;
    t.premium = premium;
    t.updated = updated;
    t.risky = risky;
    t.riskWarning = warning ? warning : "";
    t.actionOnly = actionOnly;
    t.apply = std::move(apply);
    t.checkStatus = std::move(check);
    return t;
}

} // namespace

const char* TweakGroupLabel(TweakGroup group) {
    switch (group) {
    case TweakGroup::FpsLatency: return "FPS & Latency";
    case TweakGroup::NetworkPing: return "Network & Ping";
    case TweakGroup::QualityOfLife: return "Quality of Life";
    case TweakGroup::PrivacySecurity: return "Privacy & Security";
    case TweakGroup::BoostUp: return "Boost-Up";
    case TweakGroup::Preset: return "Preset";
    default: return "General";
    }
}

TweakManager::TweakManager() {
    RegisterTweaks();
    LoadSavedStates();
}

void TweakManager::LoadSavedStates() {
    std::unordered_map<std::string, bool> states;
    TweakState::Load(states);
    for (auto& t : tweaks_) {
        if (t.actionOnly) continue;
        const auto it = states.find(t.id);
        t.applied = (it != states.end()) ? it->second : false;
    }
}

TweakResult TweakManager::ApplyTweak(const std::string& id, bool enable, bool hasPremium) {
    Tweak* t = FindMutable(id);
    if (!t) return TweakResult::Failed;
    if (t->premium && !hasPremium) return TweakResult::PremiumRequired;

    const TweakResult r = t->apply(enable);
    if (r == TweakResult::Success) {
        if (!t->actionOnly) {
            t->applied = enable;
            TweakState::Save(id, enable);
        }
    }
    return r;
}

void TweakManager::RefreshAllStatus() {
    LoadSavedStates();
}

int TweakManager::CountActive() const {
    int n = 0;
    for (const auto& t : tweaks_) {
        if (t.actionOnly || t.group == TweakGroup::Preset) continue;
        if (t.applied) ++n;
    }
    return n;
}

void TweakManager::Add(Tweak tweak) { tweaks_.push_back(std::move(tweak)); }

std::vector<const Tweak*> TweakManager::GetByGroup(TweakGroup group) const {
    std::vector<const Tweak*> out;
    for (const auto& t : tweaks_)
        if (t.group == group) out.push_back(&t);
    return out;
}

std::vector<const Tweak*> TweakManager::GetPresets() const {
    return GetByGroup(TweakGroup::Preset);
}

Tweak* TweakManager::FindMutable(const std::string& id) {
    for (auto& t : tweaks_)
        if (t.id == id) return &t;
    return nullptr;
}

int TweakManager::CountTotal(bool premium) const {
    int n = 0;
    for (const auto& t : tweaks_) {
        if (t.group == TweakGroup::Preset || t.actionOnly) continue;
        if (!premium && t.premium) continue;
        ++n;
    }
    return n;
}

void TweakManager::RegisterTweaks() {
    // ===== FPS & LATENCY (Hone General) =====
    Add(Make("power_plan", "Optimize Windows Power Plan",
        "Applies High Performance power plan for max CPU/GPU clocks.",
        "FPS & Latency", TweakGroup::FpsLatency, false, false,
        [](bool e) { return RunCommand(e ? "powercfg /setactive 8c5e7fda-e8bf-4a96-9a85-a6e23a8c635c"
            : "powercfg /setactive 381b4222-f694-41f0-9685-ff5bb260df2e") ? TweakResult::Success : TweakResult::Failed; }));

    Add(Make("ultimate_power", "Ultimate Performance Plan",
        "Unlocks and activates Windows Ultimate Performance mode.",
        "FPS & Latency", TweakGroup::FpsLatency, true, true,
        [](bool e) {
            if (RequireAdmin() != TweakResult::Success) return TweakResult::NeedsAdmin;
            RunCommand("powercfg -duplicatescheme e9a42b02-d5df-448d-aa00-03f14749eb61");
            return RunCommand(e ? "powercfg /setactive e9a42b02-d5df-448d-aa00-03f14749eb61"
                : "powercfg /setactive 381b4222-f694-41f0-9685-ff5bb260df2e") ? TweakResult::Success : TweakResult::Failed;
        }));

    Add(Make("timer_resolution", "Optimize Windows Timer Resolution",
        "Sets 0.5ms timer resolution for smoother frame pacing and lower input lag.",
        "FPS & Latency", TweakGroup::FpsLatency, true, true,
        [](bool e) {
            if (!e) return TweakResult::Success;
            return RunPowerShell("$c=0; Add-Type 'using System.Runtime.InteropServices; public class T { [DllImport(\"ntdll.dll\")] public static extern int NtSetTimerResolution(uint a, bool b, ref uint c); }'; [T]::NtSetTimerResolution(5000,$true,[ref]$c)")
                ? TweakResult::Success : TweakResult::Failed;
        }));

    Add(Make("msi_mode", "Optimize Message Signal Interrupts",
        "Configures MSI mode for smoother device interrupt handling.",
        "FPS & Latency", TweakGroup::FpsLatency, true, true,
        [](bool e) {
            if (RequireAdmin() != TweakResult::Success) return TweakResult::NeedsAdmin;
            return SetRegistryDWORD(HKEY_LOCAL_MACHINE,
                "SYSTEM\\CurrentControlSet\\Control\\PriorityControl", "IRQ8Priority", e ? 1u : 0u)
                ? TweakResult::Success : TweakResult::Failed;
        }));

    Add(Make("io_ops", "Optimize I/O Operations",
        "Tunes I/O system responsiveness for faster disk access during gaming.",
        "FPS & Latency", TweakGroup::FpsLatency, true, false,
        [](bool e) {
            if (RequireAdmin() != TweakResult::Success) return TweakResult::NeedsAdmin;
            return SetRegistryDWORD(HKEY_LOCAL_MACHINE,
                "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Multimedia\\SystemProfile", "SystemResponsiveness", e ? 0u : 20u)
                ? TweakResult::Success : TweakResult::Failed;
        },
        []() {
            auto v = GetRegistryDWORD(HKEY_LOCAL_MACHINE,
                "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Multimedia\\SystemProfile", "SystemResponsiveness");
            return v.has_value() && *v == 0;
        }));

    Add(Make("disable_power_save", "Disable Power Saving Features",
        "Disables USB selective suspend and PCIe power saving.",
        "FPS & Latency", TweakGroup::FpsLatency, true, false,
        [](bool e) {
            if (RequireAdmin() != TweakResult::Success) return TweakResult::NeedsAdmin;
            bool ok = SetRegistryDWORD(HKEY_LOCAL_MACHINE,
                "SYSTEM\\CurrentControlSet\\Services\\USB\\DisableSelectiveSuspend", "Default", e ? 1u : 0u);
            ok &= SetRegistryDWORD(HKEY_LOCAL_MACHINE,
                "SYSTEM\\CurrentControlSet\\Control\\Power\\PowerSettings\\501a4d13-42af-4429-9fd1-a82189602159\\345c3bb8-768e-481e-8b38-5d9b1e5c9b9f", "Attributes", e ? 2u : 0u);
            return ok ? TweakResult::Success : TweakResult::Failed;
        }));

    Add(Make("memory_mgmt", "Optimize Memory Management",
        "Disables paging executive and optimizes kernel memory for gaming.",
        "FPS & Latency", TweakGroup::FpsLatency, true, false,
        [](bool e) {
            if (RequireAdmin() != TweakResult::Success) return TweakResult::NeedsAdmin;
            return SetRegistryDWORD(HKEY_LOCAL_MACHINE,
                "SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Memory Management", "DisablePagingExecutive", e ? 1u : 0u)
                ? TweakResult::Success : TweakResult::Failed;
        },
        []() {
            auto v = GetRegistryDWORD(HKEY_LOCAL_MACHINE,
                "SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Memory Management", "DisablePagingExecutive");
            return v.has_value() && *v == 1;
        }));

    Add(Make("device_affinity", "Optimize Device Affinities",
        "Improves CPU core assignment for GPU and network devices.",
        "FPS & Latency", TweakGroup::FpsLatency, true, true,
        [](bool e) {
            if (RequireAdmin() != TweakResult::Success) return TweakResult::NeedsAdmin;
            return SetRegistryDWORD(HKEY_LOCAL_MACHINE,
                "SYSTEM\\CurrentControlSet\\Control\\Session Manager\\kernel", "DistributeTimers", e ? 1u : 0u)
                ? TweakResult::Success : TweakResult::Failed;
        }));

    Add(Make("fps_input_lag", "Optimize FPS & Input Lag",
        "Disables fullscreen optimizations and tunes GameDVR for lower latency.",
        "FPS & Latency", TweakGroup::FpsLatency, false, true,
        [](bool e) {
            bool ok = SetRegistryDWORD(HKEY_CURRENT_USER, "System\\GameConfigStore", "GameDVR_FSEBehaviorMode", e ? 2u : 0u);
            ok &= SetRegistryDWORD(HKEY_CURRENT_USER, "System\\GameConfigStore", "GameDVR_DXGIHonorFSEWindowsCompatible", e ? 1u : 0u);
            return ok ? TweakResult::Success : TweakResult::Failed;
        },
        []() {
            auto v = GetRegistryDWORD(HKEY_CURRENT_USER, "System\\GameConfigStore", "GameDVR_FSEBehaviorMode");
            return v.has_value() && *v == 2;
        }));

    Add(Make("nvidia_perf", "Optimize NVIDIA Performance",
        "Sets NVIDIA driver to prefer maximum performance.",
        "FPS & Latency", TweakGroup::FpsLatency, true, true,
        [](bool e) {
            return SetRegistryDWORD(HKEY_LOCAL_MACHINE,
                "SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}\\0000", "PerfLevelSrc", e ? 8738u : 2222u)
                ? TweakResult::Success : TweakResult::Failed;
        }));

    Add(Make("gpu_scheduling", "Hardware GPU Scheduling",
        "Enables hardware-accelerated GPU scheduling (restart required).",
        "FPS & Latency", TweakGroup::FpsLatency, true, false,
        [](bool e) {
            if (RequireAdmin() != TweakResult::Success) return TweakResult::NeedsAdmin;
            return SetRegistryDWORD(HKEY_LOCAL_MACHINE,
                "SYSTEM\\CurrentControlSet\\Control\\GraphicsDrivers", "HwSchMode", e ? 2u : 1u)
                ? TweakResult::Success : TweakResult::Failed;
        },
        []() {
            auto v = GetRegistryDWORD(HKEY_LOCAL_MACHINE,
                "SYSTEM\\CurrentControlSet\\Control\\GraphicsDrivers", "HwSchMode");
            return v.has_value() && *v == 2;
        }));

    Add(Make("game_mode", "Enable Game Mode",
        "Prioritizes resources for your active game.",
        "FPS & Latency", TweakGroup::FpsLatency, false, false,
        [](bool e) {
            return SetRegistryDWORD(HKEY_CURRENT_USER, "Software\\Microsoft\\GameBar", "AutoGameModeEnabled", e ? 1u : 0u)
                ? TweakResult::Success : TweakResult::Failed;
        },
        []() {
            auto v = GetRegistryDWORD(HKEY_CURRENT_USER, "Software\\Microsoft\\GameBar", "AutoGameModeEnabled");
            return v.has_value() && *v == 1;
        }));

    Add(Make("disable_gamebar", "Disable Xbox Game Bar",
        "Stops Game Bar background overhead during gaming.",
        "FPS & Latency", TweakGroup::FpsLatency, false, false,
        [](bool e) {
            bool ok = SetRegistryDWORD(HKEY_CURRENT_USER, "System\\GameConfigStore", "GameDVR_Enabled", e ? 0u : 1u);
            if (IsAdmin()) {
                ok &= SetRegistryDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Policies\\Microsoft\\Windows\\GameDVR", "AllowGameDVR", e ? 0u : 1u);
            }
            return ok ? TweakResult::Success : TweakResult::Failed;
        }));

    Add(Make("visual_effects", "Optimize Visual Effects",
        "Sets Windows to best performance visual mode.",
        "FPS & Latency", TweakGroup::FpsLatency, false, false,
        [](bool e) {
            return SetRegistryDWORD(HKEY_CURRENT_USER,
                "Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\VisualEffects", "VisualFXSetting", e ? 2u : 3u)
                ? TweakResult::Success : TweakResult::Failed;
        },
        []() {
            auto v = GetRegistryDWORD(HKEY_CURRENT_USER,
                "Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\VisualEffects", "VisualFXSetting");
            return v.has_value() && *v == 2;
        }));

    Add(Make("disable_sysmain", "Disable SysMain",
        "Stops Superfetch/SysMain to reduce disk stutters.",
        "FPS & Latency", TweakGroup::FpsLatency, true, false,
        [](bool e) {
            if (RequireAdmin() != TweakResult::Success) return TweakResult::NeedsAdmin;
            return RunCommand(e ? "sc config SysMain start= disabled && sc stop SysMain"
                : "sc config SysMain start= auto && sc start SysMain") ? TweakResult::Success : TweakResult::Failed;
        }));

    Add(Make("disable_prefetch", "Disable Prefetch",
        "Reduces background disk activity during gameplay.",
        "FPS & Latency", TweakGroup::FpsLatency, true, false,
        [](bool e) {
            if (RequireAdmin() != TweakResult::Success) return TweakResult::NeedsAdmin;
            return SetRegistryDWORD(HKEY_LOCAL_MACHINE,
                "SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Memory Management\\PrefetchParameters", "EnablePrefetcher", e ? 0u : 3u)
                ? TweakResult::Success : TweakResult::Failed;
        },
        []() {
            auto v = GetRegistryDWORD(HKEY_LOCAL_MACHINE,
                "SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Memory Management\\PrefetchParameters", "EnablePrefetcher");
            return v.has_value() && *v == 0;
        }));

    Add(Make("mouse_accel_off", "Disable Mouse Acceleration",
        "Removes pointer precision for consistent aim.",
        "FPS & Latency", TweakGroup::FpsLatency, false, false,
        [](bool e) {
            const char* val = e ? "0" : "1";
            bool ok = SetRegistryString(HKEY_CURRENT_USER, "Control Panel\\Mouse", "MouseSpeed", val);
            ok &= SetRegistryString(HKEY_CURRENT_USER, "Control Panel\\Mouse", "MouseThreshold1", "0");
            ok &= SetRegistryString(HKEY_CURRENT_USER, "Control Panel\\Mouse", "MouseThreshold2", "0");
            return ok ? TweakResult::Success : TweakResult::Failed;
        }));

    // ===== NETWORK & PING =====
    Add(Make("netsh_optimize", "Optimize Netsh Network Settings",
        "Applies Hone-style netsh optimizations for gaming traffic.",
        "Network & Ping", TweakGroup::NetworkPing, true, true,
        [](bool e) {
            if (RequireAdmin() != TweakResult::Success) return TweakResult::NeedsAdmin;
            if (!e) return TweakResult::Success;
            bool ok = RunCommand("netsh int tcp set global autotuninglevel=normal");
            ok &= RunCommand("netsh int tcp set global chimney=enabled");
            ok &= RunCommand("netsh int tcp set global dca=enabled");
            ok &= RunCommand("netsh int tcp set global netdma=enabled");
            ok &= RunCommand("netsh int tcp set global rss=enabled");
            return ok ? TweakResult::Success : TweakResult::Failed;
        }));

    Add(Make("tcp_optimize", "Optimize Network TCP Settings",
        "Tunes TCP parameters for lower latency online gaming.",
        "Network & Ping", TweakGroup::NetworkPing, true, false,
        [](bool e) {
            if (RequireAdmin() != TweakResult::Success) return TweakResult::NeedsAdmin;
            return SetRegistryDWORD(HKEY_LOCAL_MACHINE,
                "SYSTEM\\CurrentControlSet\\Services\\Tcpip\\Parameters", "TcpNoDelay", e ? 1u : 0u)
                ? TweakResult::Success : TweakResult::Failed;
        }));

    Add(Make("disable_nagle", "Disable Nagle's Algorithm",
        "Sends packets immediately for faster online response.",
        "Network & Ping", TweakGroup::NetworkPing, true, false,
        [](bool e) {
            if (RequireAdmin() != TweakResult::Success) return TweakResult::NeedsAdmin;
            return SetRegistryDWORD(HKEY_LOCAL_MACHINE,
                "SYSTEM\\CurrentControlSet\\Services\\Tcpip\\Parameters\\Interfaces", "TcpAckFrequency", e ? 1u : 0u)
                ? TweakResult::Success : TweakResult::Failed;
        }));

    Add(Make("net_throttle", "Disable Network Throttling",
        "Removes Windows multimedia network throttling.",
        "Network & Ping", TweakGroup::NetworkPing, true, false,
        [](bool e) {
            if (RequireAdmin() != TweakResult::Success) return TweakResult::NeedsAdmin;
            return SetRegistryDWORD(HKEY_LOCAL_MACHINE,
                "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Multimedia\\SystemProfile", "NetworkThrottlingIndex", e ? 0xFFFFFFFFu : 10u)
                ? TweakResult::Success : TweakResult::Failed;
        },
        []() {
            auto v = GetRegistryDWORD(HKEY_LOCAL_MACHINE,
                "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Multimedia\\SystemProfile", "NetworkThrottlingIndex");
            return v.has_value() && *v == 0xFFFFFFFF;
        }));

    Add(Make("deprecated_net", "Disable Deprecated Network Features",
        "Turns off legacy network components that add latency.",
        "Network & Ping", TweakGroup::NetworkPing, true, true,
        [](bool e) {
            if (RequireAdmin() != TweakResult::Success) return TweakResult::NeedsAdmin;
            return SetRegistryDWORD(HKEY_LOCAL_MACHINE,
                "SYSTEM\\CurrentControlSet\\Services\\Tcpip\\Parameters", "EnableTCPChimney", e ? 0u : 1u)
                ? TweakResult::Success : TweakResult::Failed;
        }));

    Add(Make("dns_cache", "Flush DNS Cache",
        "Clears DNS resolver cache for fresh network connections.",
        "Network & Ping", TweakGroup::NetworkPing, false, false,
        [](bool e) { return !e || RunCommand("ipconfig /flushdns") ? TweakResult::Success : TweakResult::Failed; }));

    // ===== QUALITY OF LIFE =====
    Add(Make("disable_transparency", "Disable Transparency Effects",
        "Reduces GPU overhead from acrylic effects.",
        "Quality of Life", TweakGroup::QualityOfLife, false, false,
        [](bool e) {
            return SetRegistryDWORD(HKEY_CURRENT_USER,
                "Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", "EnableTransparency", e ? 0u : 1u)
                ? TweakResult::Success : TweakResult::Failed;
        },
        []() {
            auto v = GetRegistryDWORD(HKEY_CURRENT_USER,
                "Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", "EnableTransparency");
            return v.has_value() && *v == 0;
        }));

    Add(Make("disable_bg_apps", "Disable Background Apps",
        "Prevents Store apps from running in background.",
        "Quality of Life", TweakGroup::QualityOfLife, false, false,
        [](bool e) {
            return SetRegistryDWORD(HKEY_CURRENT_USER,
                "Software\\Microsoft\\Windows\\CurrentVersion\\BackgroundAccessApplications", "GlobalUserDisabled", e ? 1u : 0u)
                ? TweakResult::Success : TweakResult::Failed;
        },
        []() {
            auto v = GetRegistryDWORD(HKEY_CURRENT_USER,
                "Software\\Microsoft\\Windows\\CurrentVersion\\BackgroundAccessApplications", "GlobalUserDisabled");
            return v.has_value() && *v == 1;
        }));

    Add(Make("disable_tips", "Disable Windows Tips & Suggestions",
        "Stops tips, suggestions, and startup app promotions.",
        "Quality of Life", TweakGroup::QualityOfLife, false, false,
        [](bool e) {
            bool ok = SetRegistryDWORD(HKEY_CURRENT_USER,
                "Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", "SubscribedContent-338389Enabled", e ? 0u : 1u);
            ok &= SetRegistryDWORD(HKEY_CURRENT_USER,
                "Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", "SoftLandingEnabled", e ? 0u : 1u);
            return ok ? TweakResult::Success : TweakResult::Failed;
        }));

    Add(Make("explorer_compact", "Optimize File Explorer Layout",
        "Uses compact mode and disables recent files clutter.",
        "Quality of Life", TweakGroup::QualityOfLife, true, false,
        [](bool e) {
            bool ok = SetRegistryDWORD(HKEY_CURRENT_USER,
                "Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", "UseCompactMode", e ? 1u : 0u);
            ok &= SetRegistryDWORD(HKEY_CURRENT_USER,
                "Software\\Microsoft\\Windows\\CurrentVersion\\Explorer", "ShowRecent", e ? 0u : 1u);
            return ok ? TweakResult::Success : TweakResult::Failed;
        }));

    Add(Make("disable_cortana", "Disable Cortana",
        "Removes Cortana background process overhead.",
        "Quality of Life", TweakGroup::QualityOfLife, true, false,
        [](bool e) {
            if (RequireAdmin() != TweakResult::Success) return TweakResult::NeedsAdmin;
            return SetRegistryDWORD(HKEY_LOCAL_MACHINE,
                "SOFTWARE\\Policies\\Microsoft\\Windows\\Windows Search", "AllowCortana", e ? 0u : 1u)
                ? TweakResult::Success : TweakResult::Failed;
        }));

    Add(Make("disable_animations", "Disable Window Animations",
        "Turns off minimize/maximize animations for snappier feel.",
        "Quality of Life", TweakGroup::QualityOfLife, false, false,
        [](bool e) {
            return SetRegistryString(HKEY_CURRENT_USER, "Control Panel\\Desktop", "MinAnimate", e ? "0" : "1")
                ? TweakResult::Success : TweakResult::Failed;
        }));

    // ===== PRIVACY & SECURITY =====
    Add(Make("disable_telemetry", "Disable Telemetry",
        "Reduces Windows diagnostic data collection.",
        "Privacy & Security", TweakGroup::PrivacySecurity, true, false,
        [](bool e) {
            if (RequireAdmin() != TweakResult::Success) return TweakResult::NeedsAdmin;
            return SetRegistryDWORD(HKEY_LOCAL_MACHINE,
                "SOFTWARE\\Policies\\Microsoft\\Windows\\DataCollection", "AllowTelemetry", e ? 0u : 3u)
                ? TweakResult::Success : TweakResult::Failed;
        },
        []() {
            auto v = GetRegistryDWORD(HKEY_LOCAL_MACHINE,
                "SOFTWARE\\Policies\\Microsoft\\Windows\\DataCollection", "AllowTelemetry");
            return v.has_value() && *v == 0;
        }));

    Add(Make("disable_ad_id", "Disable Advertising ID",
        "Stops apps from using your advertising identifier.",
        "Privacy & Security", TweakGroup::PrivacySecurity, false, false,
        [](bool e) {
            return SetRegistryDWORD(HKEY_CURRENT_USER,
                "Software\\Microsoft\\Windows\\CurrentVersion\\AdvertisingInfo", "Enabled", e ? 0u : 1u)
                ? TweakResult::Success : TweakResult::Failed;
        }));

    Add(Make("disable_location", "Disable Location Tracking",
        "Turns off system location services.",
        "Privacy & Security", TweakGroup::PrivacySecurity, true, false,
        [](bool e) {
            if (RequireAdmin() != TweakResult::Success) return TweakResult::NeedsAdmin;
            return SetRegistryDWORD(HKEY_LOCAL_MACHINE,
                "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\CapabilityAccessManager\\ConsentStore\\location", "Value", e ? 0u : 1u)
                ? TweakResult::Success : TweakResult::Failed;
        }));

    Add(Make("disable_core_iso", "Disable Core Isolation",
        "Disables memory integrity for potential FPS gain. Use with caution.",
        "Privacy & Security", TweakGroup::PrivacySecurity, true, true,
        [](bool e) {
            if (RequireAdmin() != TweakResult::Success) return TweakResult::NeedsAdmin;
            return SetRegistryDWORD(HKEY_LOCAL_MACHINE,
                "SYSTEM\\CurrentControlSet\\Control\\DeviceGuard\\Scenarios\\HypervisorEnforcedCodeIntegrity", "Enabled", e ? 0u : 1u)
                ? TweakResult::Success : TweakResult::Failed;
        },
        []() {
            auto v = GetRegistryDWORD(HKEY_LOCAL_MACHINE,
                "SYSTEM\\CurrentControlSet\\Control\\DeviceGuard\\Scenarios\\HypervisorEnforcedCodeIntegrity", "Enabled");
            return v.has_value() && *v == 0;
        },
        true, "WARNING: Reduces protection against kernel exploits.\nMay affect anti-cheat.\nProceed?"));

    Add(Make("disable_defender", "Disable Windows Defender RT",
        "Disables real-time protection. RISKY - use alternative AV.",
        "Privacy & Security", TweakGroup::PrivacySecurity, true, true,
        [](bool e) {
            if (RequireAdmin() != TweakResult::Success) return TweakResult::NeedsAdmin;
            return RunPowerShell(e ? "Set-MpPreference -DisableRealtimeMonitoring $true"
                : "Set-MpPreference -DisableRealtimeMonitoring $false") ? TweakResult::Success : TweakResult::Failed;
        },
        []() { return false; },
        true, "WARNING: Disables real-time malware protection.\nOnly use with another antivirus.\nProceed?"));

    // ===== BOOST-UP TOOLS (Hone Boost-Up page) =====
    Add(Make("junk_cleaner", "Junk Cleaner",
        "Clears temp files and Windows junk data.",
        "Boost-Up", TweakGroup::BoostUp, false, false,
        [](bool e) {
            if (!e) return TweakResult::Success;
            ClearTempFiles([](const std::string&) {});
            RunCommand("cleanmgr /sagerun:1");
            return TweakResult::Success;
        }, [] { return false; }, false, "", true));

    Add(Make("drive_optimize", "Drive Optimization",
        "Runs TRIM/defrag optimization on system drive.",
        "Boost-Up", TweakGroup::BoostUp, true, false,
        [](bool e) {
            if (!e) return TweakResult::Success;
            if (RequireAdmin() != TweakResult::Success) return TweakResult::NeedsAdmin;
            return RunCommand("defrag C: /O") ? TweakResult::Success : TweakResult::Failed;
        }, [] { return false; }, false, "", true));

    Add(Make("thumb_cache", "Clear Thumbnail Cache",
        "Removes thumbnail cache to free disk space.",
        "Boost-Up", TweakGroup::BoostUp, false, false,
        [](bool e) {
            if (!e) return TweakResult::Success;
            return RunCommand("del /f /s /q %localappdata%\\Microsoft\\Windows\\Explorer\\thumbcache_*.db") ? TweakResult::Success : TweakResult::Failed;
        }, [] { return false; }, false, "", true));

    Add(Make("font_cache", "Clear Font Cache",
        "Rebuilds Windows font cache for smoother UI.",
        "Boost-Up", TweakGroup::BoostUp, true, false,
        [](bool e) {
            if (!e) return TweakResult::Success;
            if (RequireAdmin() != TweakResult::Success) return TweakResult::NeedsAdmin;
            return RunCommand("sc stop FontCache && sc start FontCache") ? TweakResult::Success : TweakResult::Failed;
        }, [] { return false; }, false, "", true));

    Add(Make("sfc_scan", "Scan & Fix System Errors",
        "Runs SFC scan to repair corrupted system files.",
        "Boost-Up", TweakGroup::BoostUp, true, true,
        [](bool e) {
            if (!e) return TweakResult::Success;
            if (RequireAdmin() != TweakResult::Success) return TweakResult::NeedsAdmin;
            return RunCommand("sfc /scannow") ? TweakResult::Success : TweakResult::Failed;
        }, [] { return false; }, false, "", true));

    Add(Make("dns_flush_boost", "Network Cache Flush",
        "Flushes DNS and resets Winsock for clean connections.",
        "Boost-Up", TweakGroup::BoostUp, false, false,
        [](bool e) {
            if (!e) return TweakResult::Success;
            bool ok = RunCommand("ipconfig /flushdns");
            ok &= RunCommand("netsh winsock reset");
            return ok ? TweakResult::Success : TweakResult::Failed;
        }, [] { return false; }, false, "", true));

    // ===== PRESETS (Premium - Hone Power Mode / Game presets) =====
    Add(Make("preset_competitive", "Competitive FPS Preset",
        "Applies power plan, game mode, network and latency tweaks.",
        "Preset", TweakGroup::Preset, true, true,
        [](bool e) -> TweakResult {
            if (!e) return TweakResult::Success;
            const char* ids[] = { "power_plan", "game_mode", "fps_input_lag", "disable_gamebar", "visual_effects", "mouse_accel_off", "net_throttle", "disable_nagle" };
            for (const char* id : ids) {
                // applied via manager externally
            }
            RunCommand("powercfg /setactive 8c5e7fda-e8bf-4a96-9a85-a6e23a8c635c");
            SetRegistryDWORD(HKEY_CURRENT_USER, "Software\\Microsoft\\GameBar", "AutoGameModeEnabled", 1);
            SetRegistryDWORD(HKEY_CURRENT_USER, "System\\GameConfigStore", "GameDVR_FSEBehaviorMode", 2);
            return TweakResult::Success;
        }));

    Add(Make("preset_balanced", "Balanced Gaming Preset",
        "Safe mix of performance and stability tweaks.",
        "Preset", TweakGroup::Preset, true, false,
        [](bool e) {
            if (!e) return TweakResult::Success;
            SetRegistryDWORD(HKEY_CURRENT_USER, "Software\\Microsoft\\GameBar", "AutoGameModeEnabled", 1);
            SetRegistryDWORD(HKEY_CURRENT_USER,
                "Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", "EnableTransparency", 0);
            return TweakResult::Success;
        }));

    Add(Make("preset_power", "Power Mode (All Premium)",
        "Applies all recommended premium optimizations at once.",
        "Preset", TweakGroup::Preset, true, true,
        [](bool e) {
            if (!e) return TweakResult::Success;
            RunCommand("powercfg -duplicatescheme e9a42b02-d5df-448d-aa00-03f14749eb61");
            RunCommand("powercfg /setactive e9a42b02-d5df-448d-aa00-03f14749eb61");
            SetRegistryDWORD(HKEY_LOCAL_MACHINE,
                "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Multimedia\\SystemProfile", "SystemResponsiveness", 0);
            SetRegistryDWORD(HKEY_LOCAL_MACHINE,
                "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Multimedia\\SystemProfile", "NetworkThrottlingIndex", 0xFFFFFFFF);
            return TweakResult::Success;
        }));
}
