#pragma once

#include "imgui.h"

namespace Widgets {

ImVec4 ColAccent();
ImVec4 ColAccent2();
ImVec4 ColCard();
ImVec4 ColBg();
ImVec4 ColMuted();
ImVec4 ColOrange();
ImVec4 ColSuccess();
ImVec4 ColError();

bool NavTab(const char* label, bool selected);
bool CategoryTab(const char* label, bool selected);
bool IconNavButton(const char* icon, const char* tooltip, bool selected, ImVec2 size = ImVec2(44, 44));
bool SidebarNavItem(const char* icon, const char* label, bool selected);
bool FilterChip(const char* label, bool selected);
bool ToggleSwitch(const char* id, bool value, bool disabled = false);
bool PrimaryButton(const char* label, ImVec2 size = ImVec2(0, 0));
bool GhostButton(const char* label, ImVec2 size = ImVec2(0, 0));
bool PremiumButton(const char* label, ImVec2 size = ImVec2(0, 0));

void BeginCard(const char* id, ImVec2 size);
void EndCard();
void DrawTag(const char* text, ImVec4 color);
void DrawSectionTitle(const char* title, const char* subtitle = nullptr);
void DrawToast(const char* text, ImVec4 color);

} // namespace Widgets
