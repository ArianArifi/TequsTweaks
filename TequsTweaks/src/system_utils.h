#pragma once

#include <Windows.h>
#include <string>
#include <vector>
#include <optional>
#include <functional>

namespace SystemUtils {

bool IsAdmin();
bool RequestAdminRestart();

bool RunCommand(const std::string& command, bool hidden = true);
bool RunPowerShell(const std::string& script, bool hidden = true);

bool SetRegistryDWORD(HKEY root, const std::string& subKey, const std::string& valueName, DWORD value);
bool SetRegistryString(HKEY root, const std::string& subKey, const std::string& valueName, const std::string& value);
bool DeleteRegistryValue(HKEY root, const std::string& subKey, const std::string& valueName);
std::optional<DWORD> GetRegistryDWORD(HKEY root, const std::string& subKey, const std::string& valueName);

std::string GetCpuName();
std::string GetGpuName();
std::string GetRamInfo();
std::string GetOsVersion();
int GetLogicalCoreCount();

void ClearTempFiles(std::function<void(const std::string&)> log);

} // namespace SystemUtils
