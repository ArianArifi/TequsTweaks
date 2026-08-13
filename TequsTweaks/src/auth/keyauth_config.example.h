#pragma once

// Copy this file to keyauth_config.h and fill in your KeyAuth credentials.
// Do NOT commit keyauth_config.h with real credentials.

#define KEYAUTH_APP_NAME     "YourAppName"
#define KEYAUTH_OWNER_ID     "YOUR_OWNER_ID"
#define KEYAUTH_VERSION      "1.0"
#define KEYAUTH_API_URL      "https://keyauth.win/api/1.3/"
#define KEYAUTH_SAVE_PATH    "tequs_auth.json"

inline bool KeyAuthIsConfigured() {
    const char* ownerId = KEYAUTH_OWNER_ID;
    if (!ownerId || ownerId[0] == '\0') return false;
    if (strcmp(ownerId, "YOUR_OWNER_ID") == 0) return false;
    if (strcmp(ownerId, "ownerid") == 0) return false;
    return strlen(ownerId) == 10;
}
