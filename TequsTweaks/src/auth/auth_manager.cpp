#include "auth_manager.h"
#include "keyauth_config.h"
#include "session_manager.h"

#include "../../keyauth/auth.hpp"
#include "../../keyauth/auth_guard.hpp"
#include "../../keyauth/skStr.h"
#include "../../keyauth/storage.hpp"

#include <Windows.h>
#include <cstring>

using namespace KeyAuth;

namespace {

std::string name = skCrypt(KEYAUTH_APP_NAME).decrypt();
std::string ownerid = skCrypt(KEYAUTH_OWNER_ID).decrypt();
std::string version = skCrypt(KEYAUTH_VERSION).decrypt();
std::string url = skCrypt(KEYAUTH_API_URL).decrypt();
std::string path = skCrypt("").decrypt();

api KeyAuthApp(name, ownerid, version, url, path);

void SessionCheckThread() {
    KeyAuthApp.check(true);
    if (!KeyAuthApp.response.success) return;
    if (KeyAuthApp.response.isPaid) {
        while (true) {
            Sleep(20000);
            KeyAuthApp.check();
            if (!KeyAuthApp.response.success) return;
        }
    }
}

} // namespace

namespace Auth {

AuthManager& AuthManager::Instance() {
    static AuthManager instance;
    return instance;
}

bool AuthManager::Initialize() {
    if (state_.initialized) return true;

    state_.initialized = true;
    state_.keyAuthReady = false;

    if (!KeyAuthIsConfigured()) {
        SetMessage("KeyAuth not configured - guest mode available. Add credentials to unlock premium keys.");
        return true;
    }

    SetMessage("Connecting to KeyAuth...");
    KeyAuthApp.init();
    if (!KeyAuthApp.response.success) {
        SetMessage("KeyAuth init failed: " + KeyAuthApp.response.message + " (guest mode still works)");
        return true;
    }

    ownerIdCopy_ = ownerid;
    name.clear(); ownerid.clear(); version.clear(); url.clear(); path.clear();
    state_.keyAuthReady = true;
    SetMessage("Ready. Enter license for Premium or continue as Guest.");
    return true;
}

void AuthManager::SetMessage(const std::string& msg) {
    state_.message = msg;
    if (statusCallback_) statusCallback_(msg);
}

void AuthManager::UpdateStateFromResponse(bool remember, const std::string& displayName) {
    if (KeyAuthApp.response.success) {
        state_.tier = AccessTier::Premium;
        state_.username = KeyAuthApp.user_data.username.empty() ? displayName : KeyAuthApp.user_data.username;
        if (!KeyAuthApp.user_data.subscriptions.empty()) {
            state_.subscription = KeyAuthApp.user_data.subscriptions[0].name;
            state_.expiry = KeyAuthApp.expiry_remaining(KeyAuthApp.user_data.subscriptions[0].expiry);
        }
        Session::SavePremium(state_.username, remember);
        SetMessage("Premium unlocked as " + state_.username);
        StartSecurityThreads();
    } else {
        state_.tier = AccessTier::None;
        SetMessage("Auth failed: " + KeyAuthApp.response.message);
    }
    state_.busy = false;
}

void AuthManager::StartSecurityThreads() {
    if (securityRunning_.exchange(true)) return;
    std::thread(checkAuthenticated, ownerIdCopy_).detach();
    std::thread(SessionCheckThread).detach();
}

void AuthManager::EnterGuest(bool remember) {
    state_.tier = AccessTier::Guest;
    state_.username = "Guest";
    state_.subscription.clear();
    state_.expiry.clear();
    Session::SaveGuest(remember);
    SetMessage("Continuing as Guest - free optimizations available.");
}

void AuthManager::EnterPremiumFromAuth(const std::string& displayName, bool remember) {
    state_.tier = AccessTier::Premium;
    state_.username = displayName;
    Session::SavePremium(displayName, remember);
}

void AuthManager::AuthenticateWithLicense(const std::string& key, const std::string& tfaCode) {
    if (state_.busy) return;
    if (!state_.keyAuthReady) {
        SetMessage("Configure KeyAuth in keyauth_config.h to use license keys.");
        return;
    }

    pendingRemember_ = true;
    pendingDisplayName_ = "Premium User";
    state_.busy = true;
    SetMessage("Validating license...");

    std::thread([this, key, tfaCode]() {
        KeyAuthApp.license(key, tfaCode);
        if (KeyAuthApp.response.message == "2FA code required.") {
            SetMessage("2FA required - enter your 6-digit code");
            state_.busy = false;
            return;
        }
        if (KeyAuthApp.response.success)
            WriteToJson(KEYAUTH_SAVE_PATH, "license", key, false, "", "");
        UpdateStateFromResponse(pendingRemember_, pendingDisplayName_);
    }).detach();
}

void AuthManager::AuthenticateWithLogin(const std::string& user, const std::string& pass, const std::string& tfaCode) {
    if (state_.busy || !state_.keyAuthReady) return;
    pendingRemember_ = true;
    pendingDisplayName_ = user;
    state_.busy = true;
    SetMessage("Logging in...");

    std::thread([this, user, pass, tfaCode]() {
        KeyAuthApp.login(user, pass, tfaCode);
        if (KeyAuthApp.response.message == "2FA code required.") {
            SetMessage("2FA required - enter your 6-digit code");
            state_.busy = false;
            return;
        }
        if (KeyAuthApp.response.success)
            WriteToJson(KEYAUTH_SAVE_PATH, "username", user, true, "password", pass);
        UpdateStateFromResponse(pendingRemember_, user);
    }).detach();
}

void AuthManager::Register(const std::string& user, const std::string& pass, const std::string& key) {
    if (state_.busy || !state_.keyAuthReady) return;
    pendingRemember_ = true;
    pendingDisplayName_ = user;
    state_.busy = true;
    SetMessage("Registering...");

    std::thread([this, user, pass, key]() {
        KeyAuthApp.regstr(user, pass, key);
        UpdateStateFromResponse(pendingRemember_, user);
    }).detach();
}

void AuthManager::Logout() {
    state_.tier = AccessTier::None;
    state_.username.clear();
    state_.subscription.clear();
    state_.expiry.clear();
    std::remove(KEYAUTH_SAVE_PATH);
    Session::Clear();
    SetMessage("Logged out.");
}

} // namespace Auth
