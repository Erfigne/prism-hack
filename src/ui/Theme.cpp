#include "Theme.hpp"
#include "IconsFontAwesome6.h"
#include "../core/Options.hpp"

#include <Geode/Geode.hpp>
#include <algorithm>

using namespace geode::prelude;

namespace prism::ui {

    Fonts& fonts() {
        static Fonts f;
        return f;
    }

    void loadFonts() {
        auto& io = ImGui::GetIO();
        auto dir = Mod::get()->getResourcesDir();

        auto regularFile = dir / "Inter-Medium.ttf";
        auto boldFile = dir / "Inter-Bold.ttf";
        auto iconFile = dir / "fa-solid-900.ttf";
        bool hasIcons = iconFile.exists();
        auto regularPath = regularFile.string();
        auto boldPath = boldFile.string();
        auto iconPath = iconFile.string();

        static const ImWchar iconRanges[] = { ICON_MIN_FA, ICON_MAX_16_FA, 0 };

        auto addWithIcons = [&](std::string const& path, bool exists, float size) -> ImFont* {
            ImFont* font = nullptr;
            if (exists) {
                font = io.Fonts->AddFontFromFileTTF(path.c_str(), size);
            }
            if (!font) {
                log::warn("Prism Hack: could not load font {}, using default", path);
                font = io.Fonts->AddFontDefault();
            }
            if (hasIcons) {
                ImFontConfig cfg;
                cfg.MergeMode = true;
                cfg.PixelSnapH = true;
                cfg.GlyphMinAdvanceX = size;
                cfg.GlyphRanges = iconRanges;
                io.Fonts->AddFontFromFileTTF(iconPath.c_str(), size * 0.9f, &cfg);
            }
            return font;
        };

        fonts().regular = addWithIcons(regularPath, regularFile.exists(), 16.f);
        fonts().bold = addWithIcons(boldPath, boldFile.exists(), 17.f);
        io.FontDefault = fonts().regular;
    }

    void applyStyle() {
        auto& style = ImGui::GetStyle();
        style = ImGuiStyle();
        style.WindowPadding = {0, 0};
        style.WindowBorderSize = 0.f;
        style.WindowRounding = 0.f;
        style.PopupRounding = 14.f;
        style.PopupBorderSize = 1.f;
        style.FrameRounding = 8.f;
        style.GrabRounding = 8.f;
        style.ItemSpacing = {8, 6};
        style.ScrollbarRounding = 8.f;
        style.ScrollbarSize = 8.f;
        style.ChildRounding = 12.f;
        style.AntiAliasedFill = true;
        style.AntiAliasedLines = true;

        auto* c = style.Colors;
        c[ImGuiCol_WindowBg] = {0, 0, 0, 0};
        c[ImGuiCol_PopupBg] = {0.045f, 0.105f, 0.195f, 0.97f};
        c[ImGuiCol_Border] = {0.27f, 0.52f, 0.85f, 0.45f};
        c[ImGuiCol_Text] = pal::text;
        c[ImGuiCol_TextDisabled] = pal::textMuted;
        c[ImGuiCol_FrameBg] = {0.10f, 0.20f, 0.34f, 0.80f};
        c[ImGuiCol_FrameBgHovered] = {0.13f, 0.26f, 0.43f, 0.90f};
        c[ImGuiCol_FrameBgActive] = {0.15f, 0.30f, 0.50f, 1.00f};
        c[ImGuiCol_Button] = {0.12f, 0.36f, 0.68f, 0.85f};
        c[ImGuiCol_ButtonHovered] = {0.16f, 0.44f, 0.80f, 0.95f};
        c[ImGuiCol_ButtonActive] = {0.20f, 0.52f, 0.92f, 1.00f};
        c[ImGuiCol_SliderGrab] = {0.35f, 0.70f, 1.00f, 1.00f};
        c[ImGuiCol_SliderGrabActive] = {0.55f, 0.82f, 1.00f, 1.00f};
        c[ImGuiCol_CheckMark] = {0.40f, 0.80f, 1.00f, 1.00f};
        c[ImGuiCol_Header] = {0.12f, 0.36f, 0.68f, 0.55f};
        c[ImGuiCol_HeaderHovered] = {0.16f, 0.44f, 0.80f, 0.70f};
        c[ImGuiCol_HeaderActive] = {0.20f, 0.52f, 0.92f, 0.85f};
        c[ImGuiCol_ScrollbarBg] = {0, 0, 0, 0};
        c[ImGuiCol_ScrollbarGrab] = {0.30f, 0.50f, 0.75f, 0.50f};
        c[ImGuiCol_TextSelectedBg] = {0.25f, 0.55f, 0.95f, 0.45f};
        c[ImGuiCol_Separator] = {0.27f, 0.52f, 0.85f, 0.30f};

        ImGui::GetIO().IniFilename = nullptr;
    }


    static float s_scale = 1.f;

    float S() { return s_scale; }

    void updateScale() {
        auto& io = ImGui::GetIO();
        static auto& userScale = opt("menu.scale");
        float h = io.DisplaySize.y > 0 ? io.DisplaySize.y : 1080.f;
        float base = std::clamp(h / 1080.f, 0.6f, 2.5f);
        s_scale = base * (userScale.f > 0 ? userScale.f : 1.f);
    }

    float& menuAlpha() {
        static float a = 0.f;
        return a;
    }

    ImVec4 accent() {
        static auto& acc = opt("menu.accent");
        return {acc.col[0], acc.col[1], acc.col[2], 1.f};
    }

    ImU32 col(float r, float g, float b, float a, bool raw) {
        float alpha = raw ? a : a * menuAlpha();
        return ImGui::ColorConvertFloat4ToU32({r, g, b, std::clamp(alpha, 0.f, 1.f)});
    }

    ImU32 colv(ImVec4 c, float alphaMul, bool raw) {
        return col(c.x, c.y, c.z, c.w * alphaMul, raw);
    }

    ImVec4 mix(ImVec4 a, ImVec4 b, float t) {
        return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t};
    }

    ImVec4 lighten(ImVec4 c, float amount) {
        return mix(c, {1, 1, 1, c.w}, amount);
    }
}
