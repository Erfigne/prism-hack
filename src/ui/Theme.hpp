#pragma once

#include <imgui.h>

namespace prism::ui {

    struct Fonts {
        ImFont* regular = nullptr;  // Inter Medium + icons
        ImFont* bold = nullptr;     // Inter Bold + icons
    };

    Fonts& fonts();
    void loadFonts();
    void applyStyle();

    // global UI scale (screen height based * user setting)
    float S();
    void updateScale();

    // global fade of the menu (0..1), multiplied into every color
    float& menuAlpha();

    // accent color from the settings (defaults to Prism blue)
    ImVec4 accent();

    // color helpers; `a` gets multiplied by menuAlpha() unless raw = true
    ImU32 col(float r, float g, float b, float a, bool raw = false);
    ImU32 colv(ImVec4 c, float alphaMul = 1.f, bool raw = false);
    ImVec4 mix(ImVec4 a, ImVec4 b, float t);
    ImVec4 lighten(ImVec4 c, float amount);

    // palette
    namespace pal {
        inline constexpr ImVec4 panelTop    {0.075f, 0.165f, 0.290f, 0.90f};
        inline constexpr ImVec4 panelBottom {0.035f, 0.090f, 0.170f, 0.90f};
        inline constexpr ImVec4 headerTop   {0.095f, 0.200f, 0.340f, 0.94f};
        inline constexpr ImVec4 headerBottom{0.050f, 0.120f, 0.215f, 0.94f};
        inline constexpr ImVec4 text        {0.900f, 0.940f, 1.000f, 1.00f};
        inline constexpr ImVec4 textDim     {0.700f, 0.780f, 0.880f, 1.00f};
        inline constexpr ImVec4 textMuted   {0.520f, 0.620f, 0.740f, 1.00f};
        inline constexpr ImVec4 iconDim     {0.470f, 0.640f, 0.850f, 1.00f};
    }
}
