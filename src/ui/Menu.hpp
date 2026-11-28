#pragma once

#include <imgui.h>
#include <string>

namespace prism::ui {
    bool isMenuOpen();
    void setMenuOpen(bool open);
    void toggleMenu();

    // whole ImGui frame: HUD + menu
    void frame();

    // drawing helpers shared with the HUD
    void glassPanel(ImDrawList* dl, ImVec2 a, ImVec2 b, float rounding, ImVec4 top, ImVec4 bottom,
                    float borderAlpha, bool raw = false);

    void requestLayoutReset();

    // keybind capture: while an option is waiting for a key, the next key press is assigned to it
    bool isCapturingKeybind();
    void finishKeybindCapture(int key);
    void cancelKeybindCapture();
    std::string keyName(int key);

    // implemented in Hud.cpp
    void drawHud(ImDrawList* dl);
}
