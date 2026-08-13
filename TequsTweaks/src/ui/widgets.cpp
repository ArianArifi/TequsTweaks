#include "widgets.h"

namespace Widgets {

// Hone-inspired palette (shifted for Tequs - blue/orange on dark navy)
ImVec4 ColAccent()   { return ImVec4(0.23f, 0.51f, 0.96f, 1.0f); }   // #3B82F6
ImVec4 ColAccent2()  { return ImVec4(0.15f, 0.39f, 0.92f, 1.0f); }
ImVec4 ColCard()     { return ImVec4(0.09f, 0.11f, 0.13f, 1.0f); }   // #161B22
ImVec4 ColBg()       { return ImVec4(0.04f, 0.055f, 0.078f, 1.0f); } // #0B0E14
ImVec4 ColMuted()    { return ImVec4(0.58f, 0.62f, 0.68f, 1.0f); }
ImVec4 ColOrange()   { return ImVec4(1.00f, 0.55f, 0.20f, 1.0f); }
ImVec4 ColSuccess()  { return ImVec4(0.20f, 0.85f, 0.45f, 1.0f); }
ImVec4 ColError()    { return ImVec4(0.95f, 0.30f, 0.30f, 1.0f); }

bool NavTab(const char* label, bool selected) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1, 1, 1, 0.04f));
    ImGui::PushStyleColor(ImGuiCol_Text, selected ? ImVec4(1, 1, 1, 1) : ColMuted());
    const bool pressed = ImGui::Button(label, ImVec2(0, 34));
    if (selected) {
        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();
        dl->AddRectFilled(ImVec2(min.x, max.y - 2), ImVec2(max.x, max.y), ImGui::ColorConvertFloat4ToU32(ColOrange()), 2.0f);
    }
    ImGui::PopStyleColor(3);
    return pressed;
}

bool CategoryTab(const char* label, bool selected) {
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1, 1, 1, 0.04f));
    ImGui::PushStyleColor(ImGuiCol_Text, selected ? ColOrange() : ColMuted());
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(12, 10));
    const bool r = ImGui::Button(label);
    if (selected) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();
        dl->AddRectFilled(ImVec2(min.x, max.y - 2), ImVec2(max.x, max.y), ImGui::ColorConvertFloat4ToU32(ColOrange()), 1.0f);
    }
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(3);
    return r;
}

bool SidebarNavItem(const char* icon, const char* label, bool selected) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const ImVec2 size(188, 42);
    ImGui::InvisibleButton(label, size);
    const bool hovered = ImGui::IsItemHovered();
    const bool pressed = ImGui::IsItemClicked();

    if (selected) {
        dl->AddRectFilled(p, ImVec2(p.x + size.x, p.y + size.y),
            ImGui::ColorConvertFloat4ToU32(ImVec4(1.0f, 0.55f, 0.20f, 0.12f)), 8.0f);
        dl->AddRectFilled(ImVec2(p.x, p.y + 8), ImVec2(p.x + 3, p.y + size.y - 8),
            ImGui::ColorConvertFloat4ToU32(ColOrange()), 2.0f);
    } else if (hovered) {
        dl->AddRectFilled(p, ImVec2(p.x + size.x, p.y + size.y),
            ImGui::ColorConvertFloat4ToU32(ImVec4(1, 1, 1, 0.04f)), 8.0f);
    }

    const ImU32 iconCol = ImGui::ColorConvertFloat4ToU32(selected ? ColOrange() : ImVec4(0.65f, 0.70f, 0.78f, 1.0f));
    const ImU32 textCol = ImGui::ColorConvertFloat4ToU32(selected ? ImVec4(1, 1, 1, 1) : ColMuted());
    dl->AddText(ImVec2(p.x + 14, p.y + 12), iconCol, icon);
    dl->AddText(ImVec2(p.x + 38, p.y + 12), textCol, label);
    return pressed;
}

bool IconNavButton(const char* icon, const char* tooltip, bool selected, ImVec2 size) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton(icon, size);
    const bool hovered = ImGui::IsItemHovered();
    const bool pressed = ImGui::IsItemClicked();
    if (hovered && tooltip) ImGui::SetTooltip("%s", tooltip);

    if (selected || hovered)
        dl->AddRectFilled(p, ImVec2(p.x + size.x, p.y + size.y),
            ImGui::ColorConvertFloat4ToU32(selected ? ImVec4(0.23f, 0.51f, 0.96f, 0.2f) : ImVec4(1, 1, 1, 0.05f)), 8.0f);

    const ImVec2 ts = ImGui::CalcTextSize(icon);
    dl->AddText(ImVec2(p.x + (size.x - ts.x) * 0.5f, p.y + (size.y - ts.y) * 0.5f),
        ImGui::ColorConvertFloat4ToU32(selected ? ColAccent() : ImVec4(0.7f, 0.74f, 0.82f, 1.0f)), icon);
    return pressed;
}

bool FilterChip(const char* label, bool selected) {
    return CategoryTab(label, selected);
}

bool ToggleSwitch(const char* id, bool value, bool disabled) {
    ImGui::PushID(id);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float h = 22.0f, w = 44.0f, r = h * 0.5f;

    if (disabled) ImGui::BeginDisabled();
    ImGui::InvisibleButton("sw", ImVec2(w, h));
    const bool clicked = ImGui::IsItemClicked() && !disabled;
    if (disabled) ImGui::EndDisabled();

    const ImU32 track = value ? ImGui::ColorConvertFloat4ToU32(ColAccent()) : IM_COL32(45, 50, 60, 255);
    dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), track, r);
    const float knobX = value ? p.x + w - r : p.x + r;
    dl->AddCircleFilled(ImVec2(knobX, p.y + r), r - 2.5f, IM_COL32(255, 255, 255, 255));
    ImGui::PopID();
    return clicked;
}

bool PrimaryButton(const char* label, ImVec2 size) {
    ImGui::PushStyleColor(ImGuiCol_Button, ColAccent());
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.30f, 0.58f, 1.0f, 1.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(14, 8));
    const bool r = ImGui::Button(label, size);
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(2);
    return r;
}

bool GhostButton(const char* label, ImVec2 size) {
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(1, 1, 1, 0.04f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1, 1, 1, 0.08f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.0f);
    const bool r = ImGui::Button(label, size);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(2);
    return r;
}

bool PremiumButton(const char* label, ImVec2 size) {
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.95f, 0.62f, 0.15f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1.0f, 0.72f, 0.25f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.06f, 0.05f, 0.02f, 1.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.0f);
    const bool r = ImGui::Button(label, size);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(3);
    return r;
}

void BeginCard(const char* id, ImVec2 size) {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ColCard());
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 12.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16, 14));
    ImGui::BeginChild(id, size, true);
}

void EndCard() {
    ImGui::EndChild();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor();
}

void DrawTag(const char* text, ImVec4 color) {
    ImGui::PushStyleColor(ImGuiCol_Text, color);
    ImGui::Text("%s", text);
    ImGui::PopStyleColor();
}

void DrawSectionTitle(const char* title, const char* subtitle) {
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.96f, 0.97f, 0.99f, 1.0f));
    ImGui::Text("%s", title);
    ImGui::PopStyleColor();
    if (subtitle) {
        ImGui::PushStyleColor(ImGuiCol_Text, ColMuted());
        ImGui::Text("%s", subtitle);
        ImGui::PopStyleColor();
    }
}

void DrawToast(const char* text, ImVec4 color) {
    const ImVec2 ds = ImGui::GetIO().DisplaySize;
    const ImVec2 ts = ImGui::CalcTextSize(text);
    const ImVec2 pad(20, 12);
    const ImVec2 size(ts.x + pad.x * 2, ts.y + pad.y * 2);
    const ImVec2 pos((ds.x - size.x) * 0.5f, ds.y - 80);

    ImGui::SetNextWindowPos(pos);
    ImGui::SetNextWindowSize(size);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 10.0f);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.12f, 0.14f, 0.18f, 0.95f));
    ImGui::Begin("toast", nullptr,
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoNav);
    ImGui::PushStyleColor(ImGuiCol_Text, color);
    ImGui::Text("%s", text);
    ImGui::PopStyleColor();
    ImGui::End();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();
}

} // namespace Widgets
