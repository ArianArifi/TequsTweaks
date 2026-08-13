#include "app_ui.h"
#include "widgets.h"
#include "theme.h"
#include "../auth/auth_manager.h"
#include "../auth/keyauth_config.h"
#include "../auth/session_manager.h"
#include "../system_utils.h"

#include "imgui.h"

#include <algorithm>
#include <string>

using namespace Widgets;

namespace {

void ShowToast(AppContext& ctx, const std::string& msg, ImVec4 color) {
    ctx.toastMessage = msg;
    ctx.toastColor = color;
    ctx.toastTimer = 3.5f;
    AppUI::Log(ctx, msg);
}

void ShowTweakResult(AppContext& ctx, const Tweak& t, bool enabling, TweakResult r) {
    if (r == TweakResult::Success) {
        ShowToast(ctx, t.name + (enabling ? " successfully enabled" : " successfully disabled"), ColSuccess());
    } else if (r == TweakResult::NeedsAdmin) {
        ShowToast(ctx, "Failed to " + std::string(enabling ? "enable" : "disable") + " " + t.name + " - run as Administrator", ColError());
    } else if (r == TweakResult::PremiumRequired) {
        ShowToast(ctx, t.name + " requires Premium license", ColOrange());
        ctx.showPremiumModal = true;
    } else {
        ShowToast(ctx, "Failed to " + std::string(enabling ? "enable" : "disable") + " " + t.name, ColError());
    }
}

void SyncContext(AppContext& ctx) {
    auto& auth = Auth::AuthManager::Instance();
    ctx.hasPremium = auth.IsPremium();
    ctx.sessionMode = auth.IsPremium() ? Session::Mode::Premium : auth.IsGuest() ? Session::Mode::Guest : Session::Mode::None;
    ctx.displayName = auth.GetState().username.empty() ? "Guest" : auth.GetState().username;
}

void ApplyPreset(AppContext& ctx, const std::string& presetId) {
    if (presetId == "preset_competitive") {
        const char* ids[] = { "power_plan", "game_mode", "fps_input_lag", "disable_gamebar", "visual_effects", "mouse_accel_off" };
        int ok = 0, fail = 0;
        for (const char* id : ids) {
            TweakResult r = ctx.tweaks.ApplyTweak(id, true, ctx.hasPremium);
            if (r == TweakResult::Success) ++ok; else ++fail;
        }
        ShowToast(ctx, "Competitive preset: " + std::to_string(ok) + " enabled, " + std::to_string(fail) + " failed",
            fail ? ColOrange() : ColSuccess());
    } else if (presetId == "preset_balanced") {
        const char* ids[] = { "game_mode", "disable_transparency", "disable_bg_apps", "visual_effects" };
        int ok = 0, fail = 0;
        for (const char* id : ids) {
            TweakResult r = ctx.tweaks.ApplyTweak(id, true, ctx.hasPremium);
            if (r == TweakResult::Success) ++ok; else ++fail;
        }
        ShowToast(ctx, "Balanced preset: " + std::to_string(ok) + " enabled, " + std::to_string(fail) + " failed",
            fail ? ColOrange() : ColSuccess());
    } else if (presetId == "preset_power") {
        int ok = 0, fail = 0;
        for (const Tweak& t : ctx.tweaks.GetTweaks()) {
            if (t.group == TweakGroup::Preset || t.actionOnly || t.premium) continue;
            TweakResult r = ctx.tweaks.ApplyTweak(t.id, true, ctx.hasPremium);
            if (r == TweakResult::Success) ++ok; else ++fail;
        }
        ctx.tweaks.ApplyTweak("preset_power", true, true);
        ShowToast(ctx, "Power Mode: " + std::to_string(ok) + " tweaks enabled", ColSuccess());
    } else {
        TweakResult r = ctx.tweaks.ApplyTweak(presetId, true, ctx.hasPremium);
        if (r == TweakResult::Success) ShowToast(ctx, "Preset applied successfully", ColSuccess());
        else ShowToast(ctx, "Failed to apply preset", ColError());
    }
}

void RenderLogin(AppContext& ctx) {
    const ImVec2 ds = ImGui::GetIO().DisplaySize;

    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ds);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::Begin("TequsLoginBg", nullptr,
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar);

    ImDrawList* bg = ImGui::GetWindowDrawList();
    const ImVec2 wp = ImGui::GetWindowPos();
    bg->AddRectFilledMultiColor(wp, ImVec2(wp.x + ds.x, wp.y + ds.y),
        ImGui::ColorConvertFloat4ToU32(ColBg()),
        ImGui::ColorConvertFloat4ToU32(ImVec4(0.08f, 0.10f, 0.16f, 1.0f)),
        ImGui::ColorConvertFloat4ToU32(ImVec4(0.08f, 0.10f, 0.16f, 1.0f)),
        ImGui::ColorConvertFloat4ToU32(ColBg()));

    ImGui::SetNextWindowPos(ImVec2(ds.x * 0.5f, ds.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(480, ctx.loginView == 0 ? 460 : 420));

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 16.0f);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.09f, 0.11f, 0.14f, 0.98f));
    ImGui::Begin("TequsLogin", nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 lwp = ImGui::GetWindowPos();
    dl->AddRectFilled(lwp, ImVec2(lwp.x + ImGui::GetWindowWidth(), lwp.y + 5),
        ImGui::ColorConvertFloat4ToU32(ColOrange()), 16.0f, ImDrawFlags_RoundCornersTop);

    ImGui::SetCursorPos(ImVec2(28, 28));
    ImGui::PushStyleColor(ImGuiCol_Text, ColOrange());
    ImGui::Text("TEQUS TWEAKS");
    ImGui::PopStyleColor();
    ImGui::SetCursorPosX(28);
    ImGui::PushStyleColor(ImGuiCol_Text, ColMuted());
    ImGui::Text("Gaming PC Optimizer");
    ImGui::PopStyleColor();

    ImGui::SetCursorPos(ImVec2(24, 110));
    const auto& auth = Auth::AuthManager::Instance().GetState();

    if (ctx.loginView == 0) {
        DrawSectionTitle("Welcome back", "Free optimizations for everyone. License unlocks Premium.");
        ImGui::Spacing();
        ImGui::Text("License Key");
        ImGui::SetNextItemWidth(-1);
        ImGui::InputText("##lic", ctx.licenseKey, sizeof(ctx.licenseKey));
        ImGui::Checkbox("Remember me", &ctx.rememberMe);
        ImGui::Spacing();
        if (PrimaryButton("Unlock Premium", ImVec2(-1, 42)) && !auth.busy)
            Auth::AuthManager::Instance().AuthenticateWithLicense(ctx.licenseKey, ctx.tfaCode);
        ImGui::Spacing();
        if (GhostButton("Continue as Guest", ImVec2(-1, 38)))
            Auth::AuthManager::Instance().EnterGuest(ctx.rememberMe);
        ImGui::Spacing();
        if (GhostButton("Login with Account", ImVec2(-1, 34))) ctx.loginView = 1;
        if (GhostButton("Create Account", ImVec2(-1, 34))) ctx.loginView = 2;
    } else if (ctx.loginView == 1) {
        DrawSectionTitle("Account Login", nullptr);
        ImGui::InputText("Username", ctx.username, sizeof(ctx.username));
        ImGui::InputText("Password", ctx.password, sizeof(ctx.password), ImGuiInputTextFlags_Password);
        ImGui::Checkbox("Remember me", &ctx.rememberMe);
        if (PrimaryButton("Login", ImVec2(-1, 40)) && !auth.busy)
            Auth::AuthManager::Instance().AuthenticateWithLogin(ctx.username, ctx.password, ctx.tfaCode);
        if (GhostButton("Back", ImVec2(-1, 32))) ctx.loginView = 0;
    } else {
        DrawSectionTitle("Register", nullptr);
        ImGui::InputText("Username", ctx.username, sizeof(ctx.username));
        ImGui::InputText("Password", ctx.password, sizeof(ctx.password), ImGuiInputTextFlags_Password);
        ImGui::InputText("License Key", ctx.regKey, sizeof(ctx.regKey));
        ImGui::Checkbox("Remember me", &ctx.rememberMe);
        if (PrimaryButton("Register", ImVec2(-1, 40)) && !auth.busy)
            Auth::AuthManager::Instance().Register(ctx.username, ctx.password, ctx.regKey);
        if (GhostButton("Back", ImVec2(-1, 32))) ctx.loginView = 0;
    }

    ImGui::SetCursorPosY(ImGui::GetWindowHeight() - 56);
    ImGui::Separator();
    ImGui::Spacing();
    ImGui::PushStyleColor(ImGuiCol_Text, auth.busy ? ColOrange() : ColMuted());
    ImGui::TextWrapped("%s", auth.message.c_str());
    ImGui::PopStyleColor();

    ImGui::End();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();

    ImGui::End();
    ImGui::PopStyleVar();
}

void HandleTweakToggle(AppContext& ctx, Tweak* t) {
    if (!t) return;
    const bool locked = t->premium && !ctx.hasPremium;
    if (locked) { ctx.showPremiumModal = true; return; }

    const bool target = !t->applied;
    if (t->risky && target) {
        ctx.pendingRiskyId = t->id;
        ctx.showRiskyModal = true;
        return;
    }

    const TweakResult r = ctx.tweaks.ApplyTweak(t->id, target, ctx.hasPremium);
    ShowTweakResult(ctx, *t, target, r);
}

void RenderTweakCard(AppContext& ctx, Tweak* t) {
    BeginCard(t->id.c_str(), ImVec2(-1, 168));

    // Header row: tag + toggle on right
    ImGui::PushStyleColor(ImGuiCol_Text, ColOrange());
    ImGui::Text("%s", t->tag.c_str());
    ImGui::PopStyleColor();
    if (t->updated) { ImGui::SameLine(); DrawTag("Updated", ColAccent()); }
    if (t->premium) { ImGui::SameLine(); DrawTag("Premium", ColOrange()); }

    const bool locked = t->premium && !ctx.hasPremium;
    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 48);
    ImGui::BeginDisabled(locked);
    if (ToggleSwitch((t->id + "_sw").c_str(), t->applied, locked))
        HandleTweakToggle(ctx, t);
    ImGui::EndDisabled();

    ImGui::Spacing();
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.96f, 0.97f, 0.99f, 1.0f));
    ImGui::TextWrapped("%s", t->name.c_str());
    ImGui::PopStyleColor();
    ImGui::PushStyleColor(ImGuiCol_Text, ColMuted());
    ImGui::TextWrapped("%s", t->description.c_str());
    ImGui::PopStyleColor();

    ImGui::Spacing();
    if (locked) {
        ImGui::TextColored(ColOrange(), "Premium only");
    } else if (t->applied) {
        DrawTag("Successfully enabled", ColSuccess());
    } else {
        ImGui::TextColored(ColMuted(), "Click toggle to enable");
    }

    EndCard();
}

void RenderOptimizePage(AppContext& ctx) {
    // Header row like Hone
    if (NavTab("General", ctx.mainTab == 0)) ctx.mainTab = 0;
    ImGui::SameLine();
    if (NavTab("Presets", ctx.mainTab == 1)) ctx.mainTab = 1;

    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 170);
    if (!ctx.hasPremium && PremiumButton("Unlock Premium", ImVec2(155, 32)))
        ctx.showLoginModal = true;

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (ctx.mainTab == 0) {
        if (CategoryTab("FPS & Latency", ctx.filterGroup == 0)) ctx.filterGroup = 0;
        ImGui::SameLine();
        if (CategoryTab("Network & Ping", ctx.filterGroup == 1)) ctx.filterGroup = 1;
        ImGui::SameLine();
        if (CategoryTab("Quality of Life", ctx.filterGroup == 2)) ctx.filterGroup = 2;
        ImGui::SameLine();
        if (CategoryTab("Privacy & Security", ctx.filterGroup == 3)) ctx.filterGroup = 3;

        const int active = ctx.tweaks.CountActive();
        const int total = ctx.tweaks.CountTotal(ctx.hasPremium);
        ImGui::SameLine(ImGui::GetContentRegionAvail().x - 110);
        ImGui::PushStyleColor(ImGuiCol_Text, ColOrange());
        ImGui::Text("%d/%d enabled by Tequs", active, total);
        ImGui::PopStyleColor();

        ImGui::Spacing();

        // Game Mode strip
        BeginCard("game_mode_card", ImVec2(-1, 100));
        DrawTag("Game Mode", ColAccent());
        ImGui::SameLine(0, 16);
        if (ToggleSwitch("gm_sw", ctx.gameModeOn)) {
            Tweak* gm = ctx.tweaks.FindMutable("game_mode");
            if (gm) {
                const bool target = !gm->applied;
                const TweakResult r = ctx.tweaks.ApplyTweak("game_mode", target, ctx.hasPremium);
                ctx.gameModeOn = gm->applied;
                ShowTweakResult(ctx, *gm, target, r);
            }
        } else {
            Tweak* gm = ctx.tweaks.FindMutable("game_mode");
            if (gm) ctx.gameModeOn = gm->applied;
        }
        ImGui::SameLine();
        ImGui::TextColored(ctx.gameModeOn ? ColSuccess() : ColMuted(), ctx.gameModeOn ? "GAME MODE ON" : "GAME MODE OFF");
        ImGui::SameLine(ImGui::GetContentRegionAvail().x - 320);
        if (CategoryTab("Performance", ctx.gameMode == 0)) ctx.gameMode = 0;
        ImGui::SameLine();
        if (CategoryTab("Balanced", ctx.gameMode == 1)) ctx.gameMode = 1;
        ImGui::SameLine();
        if (CategoryTab("Custom", ctx.gameMode == 2)) ctx.gameMode = 2;
        ImGui::SameLine();
        if (PrimaryButton("Apply", ImVec2(70, 28)) && ctx.gameModeOn) {
            if (ctx.gameMode == 0) ApplyPreset(ctx, "preset_competitive");
            else if (ctx.gameMode == 1) ApplyPreset(ctx, "preset_balanced");
            else ShowToast(ctx, "Custom mode - toggle individual tweaks below", ColAccent());
        }
        EndCard();
        ImGui::Spacing();

        ImGui::BeginChild("cards_scroll", ImVec2(0, 0), false, ImGuiWindowFlags_AlwaysVerticalScrollbar);
        ImGui::Columns(3, nullptr, false);
        for (Tweak& t : ctx.tweaks.GetTweaksMutable()) {
            if (t.group == TweakGroup::Preset || t.group == TweakGroup::BoostUp || t.actionOnly) continue;
            if (ctx.filterGroup == 0 && t.group != TweakGroup::FpsLatency) continue;
            if (ctx.filterGroup == 1 && t.group != TweakGroup::NetworkPing) continue;
            if (ctx.filterGroup == 2 && t.group != TweakGroup::QualityOfLife) continue;
            if (ctx.filterGroup == 3 && t.group != TweakGroup::PrivacySecurity) continue;
            RenderTweakCard(ctx, &t);
            ImGui::Spacing();
            ImGui::NextColumn();
        }
        ImGui::Columns(1);
        ImGui::EndChild();
    } else {
        DrawSectionTitle("Presets", "One-click optimization bundles.");
        ImGui::Spacing();
        for (Tweak& p : ctx.tweaks.GetTweaksMutable()) {
            if (p.group != TweakGroup::Preset) continue;
            BeginCard(p.id.c_str(), ImVec2(-1, 95));
            DrawTag("Preset", ColAccent());
            if (p.premium) { ImGui::SameLine(); DrawTag("Premium", ColOrange()); }
            ImGui::Spacing();
            ImGui::Text("%s", p.name.c_str());
            ImGui::PushStyleColor(ImGuiCol_Text, ColMuted());
            ImGui::TextWrapped("%s", p.description.c_str());
            ImGui::PopStyleColor();
            ImGui::SameLine(ImGui::GetContentRegionAvail().x - 100);
            const bool locked = p.premium && !ctx.hasPremium;
            if (locked) { if (PremiumButton("Unlock", ImVec2(90, 30))) ctx.showPremiumModal = true; }
            else if (PrimaryButton("Apply", ImVec2(90, 30))) ApplyPreset(ctx, p.id);
            EndCard();
            ImGui::Spacing();
        }
    }
}

void RenderBoostPage(AppContext& ctx) {
    DrawSectionTitle("Boost-Up", "Maintenance tools inspired by Hone - run before gaming.");
    ImGui::Spacing();
    ImGui::Columns(2, nullptr, false);
    for (const Tweak& t : ctx.tweaks.GetTweaks()) {
        if (t.group != TweakGroup::BoostUp) continue;
        BeginCard(t.id.c_str(), ImVec2(-1, 120));
        DrawTag("Boost-Up", ColAccent2());
        ImGui::Text("%s", t.name.c_str());
        ImGui::PushStyleColor(ImGuiCol_Text, ColMuted());
        ImGui::TextWrapped("%s", t.description.c_str());
        ImGui::PopStyleColor();
        const bool locked = t.premium && !ctx.hasPremium;
        if (locked) { if (PremiumButton("Premium", ImVec2(90, 28))) ctx.showPremiumModal = true; }
        else if (PrimaryButton("Run", ImVec2(90, 28))) {
            TweakResult r = ctx.tweaks.ApplyTweak(t.id, true, ctx.hasPremium);
            if (r == TweakResult::Success) ShowToast(ctx, t.name + " completed successfully", ColSuccess());
            else ShowToast(ctx, "Failed to run " + t.name, ColError());
        }
        EndCard();
        ImGui::Spacing();
        ImGui::NextColumn();
    }
    ImGui::Columns(1);
}

void RenderHomePage(AppContext& ctx) {
    DrawSectionTitle("Dashboard", "System overview and quick actions.");
    ImGui::Spacing();
    BeginCard("sys", ImVec2(-1, 180));
    if (ImGui::BeginTable("sys", 2, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV)) {
        auto Row = [](const char* k, const char* v) {
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0); ImGui::TextDisabled("%s", k);
            ImGui::TableSetColumnIndex(1); ImGui::Text("%s", v);
        };
        Row("CPU", SystemUtils::GetCpuName().c_str());
        Row("GPU", SystemUtils::GetGpuName().c_str());
        Row("RAM", SystemUtils::GetRamInfo().c_str());
        Row("OS", SystemUtils::GetOsVersion().c_str());
        Row("Account", ctx.displayName.c_str());
        Row("Plan", ctx.hasPremium ? "Premium" : "Free / Guest");
        ImGui::EndTable();
    }
    EndCard();
    ImGui::Spacing();
    if (PrimaryButton("Apply Free Optimizations", ImVec2(220, 38))) ApplyPreset(ctx, "preset_balanced");
    ImGui::SameLine();
    if (GhostButton("Refresh Status", ImVec2(160, 38))) ctx.tweaks.RefreshAllStatus();
    ImGui::Spacing();
    BeginCard("log", ImVec2(-1, 120));
    ImGui::TextDisabled("Activity");
    ImGui::TextWrapped("%s", ctx.statusLog.c_str());
    EndCard();
}

void RenderGamesPage(AppContext& ctx) {
    DrawSectionTitle("Game Library", "Apply competitive presets for popular titles.");
    ImGui::Spacing();
    struct Game { const char* name; const char* preset; };
    const Game games[] = {
        {"Counter-Strike 2", "preset_competitive"},
        {"Valorant", "preset_competitive"},
        {"Fortnite", "preset_balanced"},
        {"Apex Legends", "preset_competitive"},
        {"League of Legends", "preset_balanced"},
        {"Minecraft", "preset_balanced"},
    };
    for (const Game& g : games) {
        BeginCard(g.name, ImVec2(260, 100));
        ImGui::Text("%s", g.name);
        ImGui::PushStyleColor(ImGuiCol_Text, ColMuted());
        ImGui::Text("Performance preset available");
        ImGui::PopStyleColor();
        ImGui::SetCursorPosY(62);
        if (PrimaryButton(("Apply##" + std::string(g.name)).c_str(), ImVec2(110, 28)))
            ApplyPreset(ctx, g.preset);
        EndCard();
        ImGui::SameLine();
    }
}

void RenderSettingsPage(AppContext& ctx) {
    DrawSectionTitle("Settings", nullptr);
    ImGui::Spacing();
    BeginCard("set", ImVec2(-1, 200));
    ImGui::Text("Account: %s", ctx.displayName.c_str());
    ImGui::Text("Tier: %s", ctx.hasPremium ? "Premium" : "Free");
    if (!Auth::AuthManager::Instance().GetState().expiry.empty())
        ImGui::Text("Expires: %s", Auth::AuthManager::Instance().GetState().expiry.c_str());
    ImGui::Spacing();
    if (!ctx.hasPremium && PremiumButton("Upgrade to Premium", ImVec2(200, 36)))
        ctx.showLoginModal = true;
    ImGui::SameLine();
    if (GhostButton("Logout", ImVec2(120, 36))) {
        Auth::AuthManager::Instance().Logout();
        ctx.loginView = 0;
    }
    EndCard();
}

void RenderModals(AppContext& ctx) {
    if (ctx.showPremiumModal) ImGui::OpenPopup("PremiumRequired");
    if (ImGui::BeginPopupModal("PremiumRequired", &ctx.showPremiumModal, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("This optimization requires Premium.");
        ImGui::Text("Enter a license key to unlock all Hone-style features.");
        if (PrimaryButton("Enter License", ImVec2(140, 32))) { ctx.showPremiumModal = false; ctx.showLoginModal = true; ImGui::CloseCurrentPopup(); }
        ImGui::SameLine();
        if (GhostButton("Cancel", ImVec2(80, 32))) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }

    if (ctx.showRiskyModal) ImGui::OpenPopup("Risky");
    if (ImGui::BeginPopupModal("Risky", &ctx.showRiskyModal, ImGuiWindowFlags_AlwaysAutoResize)) {
        for (const Tweak& t : ctx.tweaks.GetTweaks()) {
            if (t.id == ctx.pendingRiskyId) {
                ImGui::TextWrapped("%s", t.riskWarning.c_str());
                break;
            }
        }
        if (PrimaryButton("Apply Anyway", ImVec2(130, 32))) {
            Tweak* t = ctx.tweaks.FindMutable(ctx.pendingRiskyId);
            if (t) {
                const TweakResult r = ctx.tweaks.ApplyTweak(ctx.pendingRiskyId, true, ctx.hasPremium);
                ShowTweakResult(ctx, *t, true, r);
            }
            ctx.showRiskyModal = false;
            ctx.pendingRiskyId.clear();
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (GhostButton("Cancel", ImVec2(80, 32))) { ctx.pendingRiskyId.clear(); ImGui::CloseCurrentPopup(); }
        ImGui::EndPopup();
    }

    if (ctx.showLoginModal) {
        ImGui::OpenPopup("LicenseModal");
        ctx.showLoginModal = false;
    }
    if (ImGui::BeginPopupModal("LicenseModal", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::InputText("License", ctx.licenseKey, sizeof(ctx.licenseKey));
        if (PrimaryButton("Activate", ImVec2(100, 30)))
            Auth::AuthManager::Instance().AuthenticateWithLicense(ctx.licenseKey, ctx.tfaCode);
        ImGui::SameLine();
        if (GhostButton("Close", ImVec2(80, 30))) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}

void RenderMain(AppContext& ctx) {
    SyncContext(ctx);
    const ImVec2 ds = ImGui::GetIO().DisplaySize;

    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ds);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::Begin("Main", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar);

    // Left sidebar - Hone-style with labels
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.055f, 0.065f, 0.095f, 1.0f));
    ImGui::BeginChild("rail", ImVec2(220, 0), true);
    ImGui::SetCursorPos(ImVec2(16, 18));
    ImGui::PushStyleColor(ImGuiCol_Text, ColOrange());
    ImGui::Text("TEQUS");
    ImGui::PopStyleColor();
    ImGui::SetCursorPosX(16);
    ImGui::PushStyleColor(ImGuiCol_Text, ColMuted());
    ImGui::Text("Tweaks");
    ImGui::PopStyleColor();
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (SidebarNavItem("H", "Home", ctx.navPage == 0)) ctx.navPage = 0;
    if (SidebarNavItem("O", "Optimizations", ctx.navPage == 1)) ctx.navPage = 1;
    if (SidebarNavItem("B", "Boost-Up", ctx.navPage == 2)) ctx.navPage = 2;
    if (SidebarNavItem("G", "Games", ctx.navPage == 3)) ctx.navPage = 3;
    ImGui::SetCursorPosY(ds.y - 130);
    ImGui::Separator();
    ImGui::Spacing();
    if (SidebarNavItem("S", "Settings", ctx.navPage == 4)) ctx.navPage = 4;

    ImGui::SetCursorPos(ImVec2(16, ds.y - 72));
    ImGui::PushStyleColor(ImGuiCol_Text, ctx.hasPremium ? ColOrange() : ColMuted());
    ImGui::Text("%s", ctx.hasPremium ? "Premium" : "Free Plan");
    ImGui::PopStyleColor();
    ImGui::SetCursorPosX(16);
    ImGui::PushStyleColor(ImGuiCol_Text, ColMuted());
    ImGui::Text("%s", ctx.displayName.c_str());
    ImGui::PopStyleColor();
    ImGui::EndChild();
    ImGui::PopStyleColor();
    ImGui::SameLine();

    ImGui::BeginChild("body", ImVec2(0, 0), false);
    // Top accent bar
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 bp = ImGui::GetCursorScreenPos();
    dl->AddRectFilled(bp, ImVec2(bp.x + ImGui::GetContentRegionAvail().x, bp.y + 4),
        ImGui::ColorConvertFloat4ToU32(ColOrange()));

    if (!SystemUtils::IsAdmin()) {
        ImGui::SetCursorPos(ImVec2(24, 12));
        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.95f, 0.55f, 0.15f, 0.15f));
        ImGui::BeginChild("admin_warn", ImVec2(-24, 44), true);
        ImGui::TextColored(ColOrange(), "Administrator required for most tweaks.");
        ImGui::SameLine(ImGui::GetContentRegionAvail().x - 130);
        if (PremiumButton("Restart as Admin", ImVec2(120, 26)))
            SystemUtils::RequestAdminRestart();
        ImGui::EndChild();
        ImGui::PopStyleColor();
        ImGui::SetCursorPos(ImVec2(24, 64));
    } else {
        ImGui::SetCursorPos(ImVec2(24, 20));
    }

    ImGui::BeginChild("inner", ImVec2(0, 0), false);
    switch (ctx.navPage) {
    case 0: RenderHomePage(ctx); break;
    case 1: RenderOptimizePage(ctx); break;
    case 2: RenderBoostPage(ctx); break;
    case 3: RenderGamesPage(ctx); break;
    case 4: RenderSettingsPage(ctx); break;
    }
    ImGui::EndChild();
    ImGui::EndChild();

    ImGui::End();
    ImGui::PopStyleVar();
    RenderModals(ctx);
}

} // namespace

namespace AppUI {

void Log(AppContext& ctx, const std::string& msg) {
    ctx.statusLog = msg + "\n" + ctx.statusLog;
    if (ctx.statusLog.size() > 3000) ctx.statusLog.resize(3000);
}

bool TryRestoreSession(AppContext& ctx) {
    Session::SavedSession saved;
    if (!Session::Load(saved) || !saved.remember) return false;

    if (saved.mode == Session::Mode::Guest) {
        Auth::AuthManager::Instance().EnterGuest(true);
        return true;
    }
    if (saved.mode == Session::Mode::Premium) {
        Auth::AuthManager::Instance().EnterPremiumFromAuth(saved.displayName, true);
        // try auto license if keyauth ready
        if (Auth::AuthManager::Instance().GetState().keyAuthReady) {
            // license auto-login handled separately via tequs_auth.json if present
        }
        return true;
    }
    return false;
}

void RenderFrame(AppContext& ctx) {
    if (ctx.toastTimer > 0.f) {
        ctx.toastTimer -= ImGui::GetIO().DeltaTime;
        DrawToast(ctx.toastMessage.c_str(), ctx.toastColor);
    }

    if (!Auth::AuthManager::Instance().HasSession())
        RenderLogin(ctx);
    else
        RenderMain(ctx);
}

} // namespace AppUI
