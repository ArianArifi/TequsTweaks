#pragma once

#include <string>
#include <thread>
#include <atomic>
#include <functional>

namespace Auth {

enum class AccessTier {
    None,
    Guest,
    Premium
};

struct AuthState {
    bool initialized = false;
    bool keyAuthReady = false;
    bool busy = false;
    AccessTier tier = AccessTier::None;
    std::string username;
    std::string message;
    std::string subscription;
    std::string expiry;
};

class AuthManager {
public:
    static AuthManager& Instance();

    bool Initialize();
    void AuthenticateWithLicense(const std::string& key, const std::string& tfaCode = "");
    void AuthenticateWithLogin(const std::string& user, const std::string& pass, const std::string& tfaCode = "");
    void Register(const std::string& user, const std::string& pass, const std::string& key);

    void EnterGuest(bool remember);
    void EnterPremiumFromAuth(const std::string& displayName, bool remember);
    void Logout();

    const AuthState& GetState() const { return state_; }
    bool HasSession() const { return state_.tier != AccessTier::None; }
    bool IsPremium() const { return state_.tier == AccessTier::Premium; }
    bool IsGuest() const { return state_.tier == AccessTier::Guest; }

    void SetStatusCallback(std::function<void(const std::string&)> cb) { statusCallback_ = std::move(cb); }

private:
    AuthManager() = default;
    void StartSecurityThreads();
    void UpdateStateFromResponse(bool remember, const std::string& displayName);
    void SetMessage(const std::string& msg);

    AuthState state_;
    std::function<void(const std::string&)> statusCallback_;
    std::string ownerIdCopy_;
    std::atomic<bool> securityRunning_{ false };
    bool pendingRemember_ = false;
    std::string pendingDisplayName_;
};

} // namespace Auth
