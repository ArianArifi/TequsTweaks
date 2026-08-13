#include "theme.h"
#include "imgui.h"

namespace UI {

void ApplyTequsTheme() {
    ImGuiStyle& s = ImGui::GetStyle();
    ImVec4* c = s.Colors;

    c[ImGuiCol_Text]                  = ImVec4(0.92f, 0.93f, 0.96f, 1.00f);
    c[ImGuiCol_TextDisabled]          = ImVec4(0.50f, 0.54f, 0.60f, 1.00f);
    c[ImGuiCol_WindowBg]              = ImVec4(0.04f, 0.055f, 0.078f, 1.00f);
    c[ImGuiCol_ChildBg]               = ImVec4(0.09f, 0.11f, 0.13f, 1.00f);
    c[ImGuiCol_PopupBg]               = ImVec4(0.09f, 0.11f, 0.13f, 0.98f);
    c[ImGuiCol_Border]                = ImVec4(1.00f, 1.00f, 1.00f, 0.06f);
    c[ImGuiCol_FrameBg]               = ImVec4(0.12f, 0.14f, 0.18f, 1.00f);
    c[ImGuiCol_FrameBgHovered]        = ImVec4(0.16f, 0.18f, 0.24f, 1.00f);
    c[ImGuiCol_FrameBgActive]         = ImVec4(0.18f, 0.22f, 0.30f, 1.00f);
    c[ImGuiCol_CheckMark]             = ImVec4(0.23f, 0.51f, 0.96f, 1.00f);
    c[ImGuiCol_Button]                = ImVec4(0.23f, 0.51f, 0.96f, 0.85f);
    c[ImGuiCol_ButtonHovered]         = ImVec4(0.30f, 0.58f, 1.00f, 1.00f);
    c[ImGuiCol_ButtonActive]          = ImVec4(0.18f, 0.42f, 0.85f, 1.00f);
    c[ImGuiCol_Header]                = ImVec4(0.23f, 0.51f, 0.96f, 0.35f);
    c[ImGuiCol_Separator]             = ImVec4(1.00f, 1.00f, 1.00f, 0.06f);
    c[ImGuiCol_ScrollbarBg]           = ImVec4(0.04f, 0.055f, 0.078f, 0.60f);
    c[ImGuiCol_ScrollbarGrab]         = ImVec4(0.30f, 0.34f, 0.40f, 1.00f);

    s.WindowRounding = 0.0f;
    s.ChildRounding = 12.0f;
    s.FrameRounding = 8.0f;
    s.PopupRounding = 10.0f;
    s.ScrollbarRounding = 8.0f;
    s.WindowPadding = ImVec2(0, 0);
    s.FramePadding = ImVec2(10, 6);
    s.ItemSpacing = ImVec2(10, 8);
    s.WindowBorderSize = 0.0f;
    s.ChildBorderSize = 1.0f;
}

} // namespace UI
