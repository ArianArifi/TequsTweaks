#pragma once

#include "imgui.h"
#include "../auth/session_manager.h"
#include "../tweaks/tweak_manager.h"

struct AppContext {
    TweakManager tweaks;
    bool hasPremium = false;
    Session::Mode sessionMode = Session::Mode::None;
    std::string displayName = "Guest";
    int mainTab = 0;       // 0=General 1=Presets
    int navPage = 0;       // 0=Home 1=Optimize 2=Boost 3=Games 4=Settings
    int filterGroup = 0;  // 0=FPS 1=Network 2=QoL 3=Privacy
    int gameMode = 1;      // 0=Performance 1=Balanced 2=Custom
    bool gameModeOn = false;
    bool rememberMe = true;
    bool showPremiumModal = false;
    bool showRiskyModal = false;
    bool showLoginModal = false;
    std::string pendingRiskyId;
    std::string statusLog;
    char licenseKey[256]{};
    char username[128]{};
    char password[128]{};
    char regKey[256]{};
    char tfaCode[16]{};
    int loginView = 0; // 0=key 1=login 2=register
    std::string toastMessage;
    float toastTimer = 0.f;
    ImVec4 toastColor{ 1, 1, 1, 1 };
};

namespace AppUI {
    void Log(AppContext& ctx, const std::string& msg);
    void RenderFrame(AppContext& ctx);
    bool TryRestoreSession(AppContext& ctx);
}
