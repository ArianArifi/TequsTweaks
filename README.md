# Tequs Tweaks

**Tequs Tweaks** is a Windows gaming PC optimizer built in **Visual Studio C++** with **ImGui** and **DirectX 11**. It applies registry tweaks, power plans, and system maintenance tools to reduce latency, improve FPS, and streamline your setup for competitive gaming.

Free optimizations are available in **Guest mode**. **Premium** features unlock via **KeyAuth** license keys.

---

## Screenshots

> Add screenshots of the login screen, Optimizations page, and Boost-Up tools here before publishing.

---

## Features

### Authentication
- **License key** unlocks Premium
- **Continue as Guest** for free tweaks
- **Login / Register** with KeyAuth accounts
- **Remember me** session persistence
- **Logout** from Settings

### Optimizations
| Category | Examples |
|---|---|
| **FPS & Latency** | Power plan, Game Mode, GPU scheduling, visual effects, mouse acceleration, SysMain |
| **Network & Ping** | TCP tuning, Nagle disable, network throttling, DNS flush |
| **Quality of Life** | Transparency off, background apps, tips, animations |
| **Privacy & Security** | Telemetry, advertising ID, location (includes risky options with warnings) |

### Extra tools
- **Boost-Up** — junk cleaner, drive optimize, thumbnail/font cache, SFC scan, network flush
- **Presets** — Competitive, Balanced, Power Mode bundles
- **Game Mode bar** — Performance / Balanced / Custom quick apply
- **Games page** — one-click presets for CS2, Valorant, Fortnite, Apex, and more

### UX
- Dark Hone-inspired UI (sidebar, orange accents, card grid)
- Toggle feedback toasts: **successfully enabled/disabled** or **Failed to enable**
- Local tweak tracking — only counts tweaks enabled **inside Tequs**, not other optimizers on your PC
- Administrator elevation for registry and system changes

---

## Requirements

| Requirement | Details |
|---|---|
| OS | Windows 10 / 11 (x64) |
| IDE | Visual Studio 2022 or newer with **Desktop development with C++** |
| Platform toolset | v145 (VS 2026) — change in project properties if using VS 2022 (`v143`) |
| Privileges | **Administrator** (UAC prompt on launch) |

---

## Quick start

### 1. Clone the repository

```bash
git clone https://github.com/YOUR_USERNAME/TequsTweaks.git
cd TequsTweaks
```

### 2. Open the solution

Open `TequsTweaks.sln` in Visual Studio.

### 3. Configure KeyAuth

Edit `TequsTweaks/src/auth/keyauth_config.h` (copy from `keyauth_config.example.h` if missing):

```cpp
#define KEYAUTH_APP_NAME     "YourAppName"
#define KEYAUTH_OWNER_ID     "XXXXXXXXXX"   // exactly 10 characters
#define KEYAUTH_VERSION      "1.0"
```

```bash
copy TequsTweaks\src\auth\keyauth_config.example.h TequsTweaks\src\auth\keyauth_config.h
```

1. Create an app at [keyauth.cc/app](https://keyauth.cc/app/)
2. Copy **App Name** and **Owner ID** from the C++ tab
3. Generate license keys under **Licenses → Create License**
4. Rebuild the project

> Guest mode works without KeyAuth configured. Premium login requires valid credentials.

### 4. Build

1. Set configuration to **Release | x64**
2. **Build → Build Solution** (`Ctrl+Shift+B`)
3. Output: `bin/Release/TequsTweaks.exe`

Command line (Developer PowerShell):

```powershell
msbuild TequsTweaks.sln /p:Configuration=Release /p:Platform=x64
```

### 5. Run

Launch `bin/Release/TequsTweaks.exe`. Accept the UAC prompt — most tweaks need admin rights.

---

## Project structure

```
TequsTweaks/
├── TequsTweaks.sln
├── README.md
├── TequsTweaks/
│   ├── main.cpp                 # Entry point, D3D11 + ImGui loop
│   ├── app.manifest             # requireAdministrator
│   ├── src/
│   │   ├── auth/                # KeyAuth, sessions, guest/premium
│   │   ├── tweaks/              # Tweak definitions + local state
│   │   ├── ui/                  # App UI, widgets, theme
│   │   └── system_utils.cpp     # Registry, PowerShell, shell commands
│   ├── keyauth/                 # KeyAuth C++ SDK + libs
│   └── third_party/imgui/       # Dear ImGui + Win32/DX11 backends
├── bin/                         # Build output (gitignored)
└── obj/                         # Intermediate files (gitignored)
```

---

## Runtime files

Created next to the executable at runtime:

| File | Purpose |
|---|---|
| `tequs_tweaks_state.json` | Which tweaks Tequs has enabled/disabled |
| `tequs_session.json` | Remember-me session data |
| `tequs_auth.json` | KeyAuth saved license (if used) |
| `tequs_tweaks.ini` | ImGui layout preferences |

---

## Tech stack

- **C++20** — Visual Studio MSVC
- **Dear ImGui** — immediate-mode UI
- **DirectX 11** — rendering
- **KeyAuth** — license and account authentication
- **Win32 API** — registry, process elevation, system info

---

## Tweak tiers

| Tier | Access |
|---|---|
| **Free / Guest** | Basic FPS, QoL, and non-premium tweaks |
| **Premium** | Advanced network, ultimate power, presets, risky options, full Boost-Up |

Risky tweaks (e.g. Defender, Core Isolation) show a confirmation dialog before applying.

---

## Disclaimer

This software modifies Windows registry keys, services, and system settings. **Risky tweaks can reduce security and stability.**

- Use at your own risk
- Create a **System Restore point** before applying aggressive tweaks
- The author is not responsible for damage, bans, or data loss
- Not affiliated with Hone or any third-party optimizer

---

## License

This repository is provided as source code for your own project. Third-party components (ImGui, KeyAuth SDK, libcurl, libsodium) remain under their respective licenses.

---

## Author

**Tequs** — Gaming PC optimization tools

If this project helped you, consider starring the repo on GitHub.
