#pragma once

#include <string>
#include <unordered_map>

namespace TweakState {

void Load(std::unordered_map<std::string, bool>& states);
void Save(const std::string& id, bool enabled);
bool IsEnabled(const std::string& id);
void ClearAll();

} // namespace TweakState
