#include "system_utils.h"

#include <Windows.h>
#include <intrin.h>
#include <filesystem>
#include <sstream>
#include <fstream>
#include <vector>

#pragma comment(lib, "advapi32.lib")

namespace SystemUtils {

bool IsAdmin() {
    BOOL elevated = FALSE;
    HANDLE token = nullptr;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) {
        TOKEN_ELEVATION elevation{};
        DWORD size = sizeof(elevation);
        if (GetTokenInformation(token, TokenElevation, &elevation, sizeof(elevation), &size))
            elevated = elevation.TokenIsElevated;
        CloseHandle(token);
    }
    return elevated == TRUE;
}

bool RequestAdminRestart() {
    wchar_t path[MAX_PATH]{};
    if (!GetModuleFileNameW(nullptr, path, MAX_PATH))
        return false;

    SHELLEXECUTEINFOW sei{};
    sei.cbSize = sizeof(sei);
    sei.lpVerb = L"runas";
    sei.lpFile = path;
    sei.nShow = SW_NORMAL;
    return ShellExecuteExW(&sei) == TRUE;
}

bool RunCommand(const std::string& command, bool hidden) {
    STARTUPINFOA si{};
    si.cb = sizeof(si);
    if (hidden) {
        si.dwFlags = STARTF_USESHOWWINDOW;
        si.wShowWindow = SW_HIDE;
    }
    PROCESS_INFORMATION pi{};
    std::string cmd = "cmd.exe /C " + command;
    std::vector<char> cmdLine(cmd.begin(), cmd.end());
    cmdLine.push_back('\0');
    if (!CreateProcessA(nullptr, cmdLine.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi))
        return false;
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD exitCode = 1;
    GetExitCodeProcess(pi.hProcess, &exitCode);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return exitCode == 0;
}

bool RunPowerShell(const std::string& script, bool hidden) {
    std::string cmd = "powershell.exe -NoProfile -ExecutionPolicy Bypass -Command \"" + script + "\"";
    return RunCommand(cmd, hidden);
}

bool SetRegistryDWORD(HKEY root, const std::string& subKey, const std::string& valueName, DWORD value) {
    HKEY key = nullptr;
    if (RegCreateKeyExA(root, subKey.c_str(), 0, nullptr, REG_OPTION_NON_VOLATILE, KEY_SET_VALUE, nullptr, &key, nullptr) != ERROR_SUCCESS)
        return false;
    const LSTATUS result = RegSetValueExA(key, valueName.c_str(), 0, REG_DWORD, reinterpret_cast<const BYTE*>(&value), sizeof(value));
    RegCloseKey(key);
    return result == ERROR_SUCCESS;
}

bool SetRegistryString(HKEY root, const std::string& subKey, const std::string& valueName, const std::string& value) {
    HKEY key = nullptr;
    if (RegCreateKeyExA(root, subKey.c_str(), 0, nullptr, REG_OPTION_NON_VOLATILE, KEY_SET_VALUE, nullptr, &key, nullptr) != ERROR_SUCCESS)
        return false;
    const LSTATUS result = RegSetValueExA(key, valueName.c_str(), 0, REG_SZ,
        reinterpret_cast<const BYTE*>(value.c_str()), static_cast<DWORD>(value.size() + 1));
    RegCloseKey(key);
    return result == ERROR_SUCCESS;
}

bool DeleteRegistryValue(HKEY root, const std::string& subKey, const std::string& valueName) {
    HKEY key = nullptr;
    if (RegOpenKeyExA(root, subKey.c_str(), 0, KEY_SET_VALUE, &key) != ERROR_SUCCESS)
        return false;
    const LSTATUS result = RegDeleteValueA(key, valueName.c_str());
    RegCloseKey(key);
    return result == ERROR_SUCCESS;
}

std::optional<DWORD> GetRegistryDWORD(HKEY root, const std::string& subKey, const std::string& valueName) {
    HKEY key = nullptr;
    if (RegOpenKeyExA(root, subKey.c_str(), 0, KEY_READ, &key) != ERROR_SUCCESS)
        return std::nullopt;

    DWORD value = 0;
    DWORD size = sizeof(value);
    DWORD type = 0;
    const LSTATUS result = RegQueryValueExA(key, valueName.c_str(), nullptr, &type, reinterpret_cast<LPBYTE>(&value), &size);
    RegCloseKey(key);

    if (result != ERROR_SUCCESS || type != REG_DWORD)
        return std::nullopt;
    return value;
}

std::string GetCpuName() {
    int cpuInfo[4]{};
    char brand[0x40]{};
    __cpuid(cpuInfo, 0x80000002);
    memcpy(brand, cpuInfo, sizeof(cpuInfo));
    __cpuid(cpuInfo, 0x80000003);
    memcpy(brand + 16, cpuInfo, sizeof(cpuInfo));
    __cpuid(cpuInfo, 0x80000004);
    memcpy(brand + 32, cpuInfo, sizeof(cpuInfo));
    return std::string(brand);
}

std::string GetGpuName() {
    DISPLAY_DEVICEA device{};
    device.cb = sizeof(device);
    if (EnumDisplayDevicesA(nullptr, 0, &device, 0))
        return device.DeviceString;
    return "Unknown GPU";
}

std::string GetRamInfo() {
    MEMORYSTATUSEX mem{};
    mem.dwLength = sizeof(mem);
    if (!GlobalMemoryStatusEx(&mem))
        return "Unknown";
    const unsigned long long totalGb = mem.ullTotalPhys / (1024ull * 1024ull * 1024ull);
    return std::to_string(totalGb) + " GB";
}

std::string GetOsVersion() {
    OSVERSIONINFOEXW osvi{};
    osvi.dwOSVersionInfoSize = sizeof(osvi);
#pragma warning(push)
#pragma warning(disable : 4996)
    if (GetVersionExW(reinterpret_cast<OSVERSIONINFOW*>(&osvi))) {
#pragma warning(pop)
        return "Windows " + std::to_string(osvi.dwMajorVersion) + "." + std::to_string(osvi.dwMinorVersion);
    }
    return "Windows";
}

int GetLogicalCoreCount() {
    SYSTEM_INFO info{};
    GetSystemInfo(&info);
    return static_cast<int>(info.dwNumberOfProcessors);
}

void ClearTempFiles(std::function<void(const std::string&)> log) {
    namespace fs = std::filesystem;
    const std::vector<std::string> paths = {
        std::string(getenv("TEMP") ? getenv("TEMP") : ""),
        std::string(getenv("TMP") ? getenv("TMP") : ""),
        "C:\\Windows\\Temp"
    };

    for (const auto& base : paths) {
        if (base.empty() || !fs::exists(base))
            continue;
        try {
            for (const auto& entry : fs::directory_iterator(base)) {
                try {
                    if (entry.is_regular_file()) {
                        fs::remove(entry.path());
                        log("Removed: " + entry.path().filename().string());
                    }
                } catch (...) {}
            }
        } catch (...) {}
    }
}

} // namespace SystemUtils
