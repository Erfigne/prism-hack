#include "Menu.hpp"
#include "Theme.hpp"
#include "IconsFontAwesome6.h"
#include "../core/Options.hpp"

#include <Geode/Geode.hpp>
#include <imgui-cocos.hpp>
#include <imgui_internal.h>
#include <misc/cpp/imgui_stdlib.h>

#include <algorithm>
#include <cctype>
#include <cfloat>
#include <unordered_map>

using namespace geode::prelude;

namespace prism::win32 {
    void lockCursor(bool lock);
}

namespace prism::ui {

    // ------------------------------------------------------------ state

    static bool s_open = false;
    static bool s_layoutReset = false;
    static ImVec2 s_lastDisplay = {0, 0};
    static std::string s_search;
    static std::unordered_map<Option const*, float> s_anim;
    static std::unordered_map<std::string, bool> s_dragged;
    static std::unordered_map<std::string, float> s_chevron;
    static Option* s_capture = nullptr;

    bool isMenuOpen() { return s_open; }

    void setMenuOpen(bool open) {
        if (s_open == open) return;
        s_open = open;
        ImGuiCocos::get().setInputMode(open ? ImGuiCocos::InputMode::Blocking : ImGuiCocos::InputMode::Default);

        // GD hides the cursor while playing, so show it while the menu is open
        auto* pl = PlayLayer::get();
        if (auto* view = CCEGLView::sharedOpenGLView()) {
            if (open) {
                view->showCursor(true);
            } else if (pl && !pl->m_isPaused && !pl->m_hasCompletedLevel) {
                view->showCursor(false);
            }
        }
        if (!open) {
            Registry::get().saveLayout();
        }
    }

    void toggleMenu() { setMenuOpen(!s_open); }

    void requestLayoutReset() { s_layoutReset = true; }

    bool isCapturingKeybind() { return s_capture != nullptr; }

    void finishKeybindCapture(int key) {
        if (!s_capture) return;
        s_capture->keybind = key;
        s_capture->saveKeybind();
        s_capture = nullptr;
    }

    void cancelKeybindCapture() { s_capture = nullptr; }

    std::string keyName(int key) {
        if (key == 0) return "None";
        auto* kd = CCDirector::sharedDirector()->getKeyboardDispatcher();
        const char* name = kd ? kd->keyToString(static_cast<enumKeyCodes>(key)) : nullptr;
        if (!name || !*name) return fmt::format("Key {}", key);
        return name;
    }

    // ------------------------------------------------------------ helpers

    static ImVec2 textSize(ImFont* f, float size, const char* t) {
        return f->CalcTextSizeA(size, FLT_MAX, 0.f, t);
    }

    static float approach(float cur, float target, float speed) {
        float dt = ImGui::GetIO().DeltaTime;
        float k = 1.f - std::exp(-speed * dt);
        return cur + (target - cur) * k;
    }

    static std::string lower(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
        return s;
    }

    static bool matchesSearch(Option const& o) {
        if (s_search.empty()) return true;
        auto q = lower(s_search);
        if (lower(o.name).find(q) != std::string::npos) return true;
        for (auto* c : o.children) {
            if (lower(c->name).find(q) != std::string::npos) return true;
        }
        return false;
    }

    void glassPanel(ImDrawList* dl, ImVec2 a, ImVec2 b, float r, ImVec4 top, ImVec4 bottom,
                    float borderAlpha, bool raw) {
        float s = S();
        // soft shadow
        for (int i = 1; i <= 3; i++) {
            float o = i * 2.f * s;
            dl->AddRectFilled({a.x - o * 0.5f, a.y - o * 0.25f + 2 * s}, {b.x + o * 0.5f, b.y + o + 2 * s},
                              col(0.f, 0.f, 0.02f, 0.10f / i, raw), r + o);
        }
        // gradient fill
        int v0 = dl->VtxBuffer.Size;
        dl->AddRectFilled(a, b, colv(top, 1.f, raw), r);
        int v1 = dl->VtxBuffer.Size;
        ImGui::ShadeVertsLinearColorGradientKeepAlpha(dl, v0, v1, a, {a.x, b.y}, colv(top, 1.f, raw),
                                                      colv(bottom, 1.f, raw));
        // glass sheen on the top half
        dl->AddRectFilled(a, {b.x, a.y + (b.y - a.y) * 0.42f}, col(1.f, 1.f, 1.f, 0.030f, raw), r,
                          ImDrawFlags_RoundCornersTop);
        // border + top highlight
        auto ac = accent();
        dl->AddRect(a, b, col(ac.x * 0.8f + 0.1f, ac.y * 0.8f + 0.15f, ac.z * 0.8f + 0.2f, borderAlpha, raw), r, 0,
                    1.2f * s);
        dl->AddLine({a.x + r, a.y + 1.5f * s}, {b.x - r, a.y + 1.5f * s}, col(1.f, 1.f, 1.f, 0.10f, raw), 1.f * s);
    }

    static void tooltip(Option const& o) {
        if (o.desc.empty()) return;
        if (!ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) return;
        float s = S();
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {12 * s, 9 * s});
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 10 * s);
        ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 10 * s);
        ImGui::PushFont(fonts().regular, 14.f * s);
        if (ImGui::BeginTooltip()) {
            ImGui::PushTextWrapPos(250 * s);
            ImGui::TextUnformatted(o.desc.c_str());
            ImGui::PopTextWrapPos();
            ImGui::EndTooltip();
        }
        ImGui::PopFont();
        ImGui::PopStyleVar(3);
    }

    // ------------------------------------------------------------ rows

    static constexpr float ROW_H = 34.f;
    static constexpr float SLIDER_H = 48.f;
    static constexpr float TEXT_H = 60.f;
    static constexpr float SECTION_H = 28.f;

    static float rowHeight(Option const& o) {
        switch (o.kind) {
            case Kind::Float:
            case Kind::Int: return SLIDER_H;
            case Kind::Text: return TEXT_H;
            default: return ROW_H;
        }
    }

    static void drawRowBackground(ImDrawList* dl, ImVec2 a, ImVec2 b, float active, bool hovered, bool held) {
        float s = S();
        float r = 10.f * s;
        auto ac = accent();
        if (active > 0.01f) {
            // glow
            dl->AddRectFilled({a.x - 2 * s, a.y - 2 * s}, {b.x + 2 * s, b.y + 2 * s},
                              col(ac.x, ac.y, ac.z, 0.10f * active), r + 2 * s);
            int v0 = dl->VtxBuffer.Size;
            dl->AddRectFilled(a, b, col(ac.x, ac.y, ac.z, 0.80f * active), r);
            int v1 = dl->VtxBuffer.Size;
            auto left = colv(mix(ac, {0.05f, 0.10f, 0.20f, 1.f}, 0.25f), 0.80f * active);
            auto right = colv(mix(ac, {0.03f, 0.08f, 0.16f, 1.f}, 0.62f), 0.60f * active);
            ImGui::ShadeVertsLinearColorGradientKeepAlpha(dl, v0, v1, a, {b.x, a.y}, left, right);
            dl->AddRect(a, b, colv(lighten(ac, 0.35f), 0.55f * active), r, 0, 1.f * s);
            dl->AddLine({a.x + r, a.y + 1.2f * s}, {b.x - r, a.y + 1.2f * s}, col(1, 1, 1, 0.16f * active), 1.f * s);
        }
        if (hovered && active < 0.99f) {
            dl->AddRectFilled(a, b, col(1, 1, 1, held ? 0.08f : 0.045f), r);
        }
    }

    static void drawIcon(ImDrawList* dl, ImVec2 rowA, float h, const char* icon, ImU32 c) {
        if (!icon) icon = ICON_FA_CIRCLE_DOT;
        float s = S();
        float size = 15.f * s;
        auto ts = textSize(fonts().regular, size, icon);
        ImVec2 p = {rowA.x + 14.f * s + (18.f * s - ts.x) * 0.5f, rowA.y + (h - ts.y) * 0.5f};
        dl->AddText(fonts().regular, size, p, c, icon);
    }

    static bool drawRow(Option& o, float width, bool inPopup);

    static void drawKeybindRow(Option& o, float width) {
        float s = S();
        auto* dl = ImGui::GetWindowDrawList();
        float h = ROW_H * s;
        ImVec2 start = ImGui::GetCursorScreenPos();
        ImVec2 a = {start.x + 4.f * s, start.y};
        ImVec2 b = {start.x + width - 4.f * s, start.y + h};
        ImGui::SetCursorScreenPos(a);
        ImGui::InvisibleButton("##keybind", {b.x - a.x, h},
                               ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);
        bool hovered = ImGui::IsItemHovered();
        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) s_capture = &o;
        if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
            o.keybind = 0;
            o.saveKeybind();
            if (s_capture == &o) s_capture = nullptr;
        }
        bool capturing = s_capture == &o;
        if (hovered) dl->AddRectFilled(a, b, col(1, 1, 1, 0.045f), 10.f * s);
        drawIcon(dl, a, h, ICON_FA_KEYBOARD, colv(pal::iconDim));
        auto ts = textSize(fonts().regular, 15.f * s, "Keybind");
        dl->AddText(fonts().regular, 15.f * s, {a.x + 42.f * s, a.y + (h - ts.y) * 0.5f}, colv(pal::textDim),
                    "Keybind");
        std::string val = capturing ? "Press a key..." : keyName(o.keybind);
        auto vs = textSize(fonts().bold, 13.f * s, val.c_str());
        ImVec2 pa = {b.x - vs.x - 22.f * s, a.y + (h - 22.f * s) * 0.5f};
        ImVec2 pb = {b.x - 6.f * s, pa.y + 22.f * s};
        auto ac = accent();
        dl->AddRectFilled(pa, pb, colv(ac, capturing ? 0.45f : 0.22f), 7.f * s);
        dl->AddRect(pa, pb, colv(lighten(ac, 0.3f), 0.45f), 7.f * s, 0, 1.f * s);
        dl->AddText(fonts().bold, 13.f * s, {pa.x + 8.f * s, a.y + (h - vs.y) * 0.5f}, colv(lighten(ac, 0.7f)),
                    val.c_str());
        if (hovered && ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
            ImGui::SetTooltip("Clic: asignar tecla  ·  Clic derecho: quitar  ·  Esc: cancelar");
        }
        ImGui::SetCursorScreenPos({start.x, b.y + 3.f * s});
        ImGui::Dummy({width, 0});
    }

    static void openChildrenPopup(Option& o) {
        ImGui::OpenPopup(("##sub_" + o.id).c_str());
    }

    static void drawChildrenPopup(Option& o) {
        float s = S();
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {8 * s, 10 * s});
        ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 14 * s);
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {0, 2 * s});
        ImGui::PushStyleColor(ImGuiCol_PopupBg, ImVec4{0.040f, 0.095f, 0.180f, 0.97f * menuAlpha()});
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4{accent().x, accent().y, accent().z, 0.45f * menuAlpha()});
        if (ImGui::BeginPopup(("##sub_" + o.id).c_str(), ImGuiWindowFlags_NoMove)) {
            float w = 262.f * s;
            auto* dl = ImGui::GetWindowDrawList();
            // title
            ImVec2 p = ImGui::GetCursorScreenPos();
            dl->AddText(fonts().bold, 15.f * s, {p.x + 12 * s, p.y + 2 * s}, colv(pal::text), o.name.c_str());
            dl->AddText(fonts().regular, 13.f * s,
                        {p.x + w - 12 * s - textSize(fonts().regular, 13.f * s, ICON_FA_SLIDERS).x, p.y + 4 * s},
                        colv(pal::textMuted), ICON_FA_SLIDERS);
            ImGui::Dummy({w, 26 * s});
            dl->AddLine({p.x + 10 * s, p.y + 25 * s}, {p.x + w - 10 * s, p.y + 25 * s},
                        colv(accent(), 0.25f), 1.f * s);
            ImGui::Dummy({w, 4 * s});
            for (auto* c : o.children) {
                drawRow(*c, w, true);
            }
            if (o.canHaveKeybind()) drawKeybindRow(o, w);
            ImGui::EndPopup();
        }
        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(3);
    }

    static void drawColorPopup(Option& o) {
        float s = S();
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {10 * s, 10 * s});
        ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 14 * s);
        ImGui::PushStyleColor(ImGuiCol_PopupBg, ImVec4{0.040f, 0.095f, 0.180f, 0.97f * menuAlpha()});
        if (ImGui::BeginPopup(("##col_" + o.id).c_str())) {
            ImGui::PushFont(fonts().regular, 14.f * s);
            ImGui::SetNextItemWidth(220 * s);
            if (ImGui::ColorPicker4("##picker", o.col,
                                    ImGuiColorEditFlags_NoSidePreview | ImGuiColorEditFlags_AlphaBar |
                                    ImGuiColorEditFlags_PickerHueWheel)) {
                if (o.onChange) o.onChange(o);
            }
            if (ImGui::IsItemDeactivatedAfterEdit()) o.save();
            if (ImGui::Button("Reset", {220 * s, 0})) o.resetToDefault();
            ImGui::PopFont();
            ImGui::EndPopup();
        }
        ImGui::PopStyleColor();
        ImGui::PopStyleVar(2);
    }

    // returns true when the value changed
    static bool drawRow(Option& o, float width, bool inPopup) {
        if (!inPopup && !matchesSearch(o)) return false;

        float s = S();
        auto* dl = ImGui::GetWindowDrawList();
        float h = rowHeight(o) * s;
        float margin = (inPopup ? 4.f : 10.f) * s;
        ImVec2 start = ImGui::GetCursorScreenPos();
        ImVec2 a = {start.x + margin, start.y};
        ImVec2 b = {start.x + width - margin, start.y + h};

        ImGui::PushID(o.id.c_str());
        ImGui::SetCursorScreenPos(a);
        ImGui::InvisibleButton("##row", {b.x - a.x, h},
                               ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);
        bool hovered = ImGui::IsItemHovered();
        bool held = ImGui::IsItemActive();
        bool leftClick = ImGui::IsItemClicked(ImGuiMouseButton_Left);
        bool rightClick = ImGui::IsItemClicked(ImGuiMouseButton_Right);
        tooltip(o);

        bool changed = false;
        float& anim = s_anim[&o];

        // gear area (sub-settings)
        bool gearHovered = false;
        float gearX = b.x - 28.f * s;
        if (o.hasChildren()) {
            auto mp = ImGui::GetIO().MousePos;
            gearHovered = hovered && mp.x >= gearX;
        }

        switch (o.kind) {
            case Kind::Toggle: {
                if (leftClick && !gearHovered) {
                    o.on = !o.on;
                    o.changed();
                    changed = true;
                }
                if ((leftClick && gearHovered) || rightClick) openChildrenPopup(o);
                anim = approach(anim, o.on ? 1.f : 0.f, 18.f);
                break;
            }
            case Kind::Button: {
                if (leftClick) {
                    anim = 1.f;
                    if (o.onPress) o.onPress();
                }
                if (rightClick) openChildrenPopup(o);
                anim = approach(anim, 0.f, 6.f);
                break;
            }
            case Kind::Choice: {
                int n = static_cast<int>(o.choices.size());
                if (n > 0 && (leftClick || rightClick)) {
                    o.i = (o.i + (leftClick ? 1 : n - 1)) % n;
                    o.changed();
                    changed = true;
                }
                anim = approach(anim, 0.f, 10.f);
                break;
            }
            case Kind::Color: {
                if (leftClick) ImGui::OpenPopup(("##col_" + o.id).c_str());
                if (rightClick) o.resetToDefault();
                anim = approach(anim, 0.f, 10.f);
                break;
            }
            default:
                anim = approach(anim, 0.f, 10.f);
                break;
        }

        // background (sliders and text inputs use a subtle card)
        if (o.kind == Kind::Float || o.kind == Kind::Int || o.kind == Kind::Text) {
            dl->AddRectFilled(a, b, col(1, 1, 1, hovered ? 0.050f : 0.028f), 10.f * s);
        } else {
            drawRowBackground(dl, a, b, anim, hovered, held);
        }

        auto ac = accent();
        ImU32 iconCol = colv(mix(pal::iconDim, lighten(ac, 0.55f), anim));
        ImU32 textCol = colv(mix(pal::textDim, {1, 1, 1, 1}, anim));
        float labelX = a.x + 42.f * s;
        float fontSize = 15.f * s;

        switch (o.kind) {
            case Kind::Toggle:
            case Kind::Button: {
                drawIcon(dl, a, h, o.icon, iconCol);
                auto ts = textSize(fonts().regular, fontSize, o.name.c_str());
                dl->AddText(fonts().regular, fontSize, {labelX, a.y + (h - ts.y) * 0.5f}, textCol, o.name.c_str());
                if (o.kind == Kind::Toggle && o.hasChildren()) {
                    auto gc = gearHovered ? colv(lighten(ac, 0.6f)) : colv(pal::textMuted, 0.9f);
                    auto gs = textSize(fonts().regular, 13.f * s, ICON_FA_SLIDERS);
                    dl->AddText(fonts().regular, 13.f * s, {gearX + (20.f * s - gs.x) * 0.5f, a.y + (h - gs.y) * 0.5f},
                                gc, ICON_FA_SLIDERS);
                }
                static auto& viewKeys = opt("keybinds.view");
                if (viewKeys.on && o.keybind != 0 && !inPopup) {
                    auto kn = keyName(o.keybind);
                    auto ks = textSize(fonts().bold, 11.f * s, kn.c_str());
                    float right = (o.hasChildren() || o.kind == Kind::Button) ? gearX - 4.f * s : b.x - 8.f * s;
                    ImVec2 ka = {right - ks.x - 12.f * s, a.y + (h - 18.f * s) * 0.5f};
                    ImVec2 kb = {right, ka.y + 18.f * s};
                    dl->AddRectFilled(ka, kb, col(0.f, 0.04f, 0.10f, 0.45f), 5.f * s);
                    dl->AddRect(ka, kb, colv(lighten(ac, 0.3f), 0.40f), 5.f * s, 0, 1.f * s);
                    dl->AddText(fonts().bold, 11.f * s, {ka.x + 6.f * s, a.y + (h - ks.y) * 0.5f},
                                colv(pal::textDim), kn.c_str());
                }
                if (o.kind == Kind::Button) {
                    auto cs = textSize(fonts().regular, 12.f * s, ICON_FA_CHEVRON_RIGHT);
                    dl->AddText(fonts().regular, 12.f * s, {b.x - 20.f * s, a.y + (h - cs.y) * 0.5f},
                                colv(pal::textMuted), ICON_FA_CHEVRON_RIGHT);
                }
                break;
            }
            case Kind::Choice: {
                drawIcon(dl, a, h, o.icon ? o.icon : ICON_FA_LIST, iconCol);
                auto ts = textSize(fonts().regular, fontSize, o.name.c_str());
                dl->AddText(fonts().regular, fontSize, {labelX, a.y + (h - ts.y) * 0.5f}, textCol, o.name.c_str());
                std::string val = o.choices.empty() ? "-" : o.choices[std::clamp(o.i, 0, (int)o.choices.size() - 1)];
                auto vs = textSize(fonts().bold, 13.f * s, val.c_str());
                ImVec2 pa = {b.x - vs.x - 22.f * s, a.y + (h - 22.f * s) * 0.5f};
                ImVec2 pb = {b.x - 6.f * s, pa.y + 22.f * s};
                dl->AddRectFilled(pa, pb, colv(ac, 0.22f), 7.f * s);
                dl->AddRect(pa, pb, colv(lighten(ac, 0.3f), 0.45f), 7.f * s, 0, 1.f * s);
                dl->AddText(fonts().bold, 13.f * s, {pa.x + 8.f * s, a.y + (h - vs.y) * 0.5f},
                            colv(lighten(ac, 0.7f)), val.c_str());
                break;
            }
            case Kind::Color: {
                drawIcon(dl, a, h, o.icon ? o.icon : ICON_FA_PALETTE, iconCol);
                auto ts = textSize(fonts().regular, fontSize, o.name.c_str());
                dl->AddText(fonts().regular, fontSize, {labelX, a.y + (h - ts.y) * 0.5f}, textCol, o.name.c_str());
                ImVec2 c = {b.x - 18.f * s, a.y + h * 0.5f};
                dl->AddCircleFilled(c, 9.f * s, col(o.col[0], o.col[1], o.col[2], 1.f), 24);
                dl->AddCircle(c, 10.5f * s, col(1, 1, 1, 0.55f), 24, 1.2f * s);
                break;
            }
            case Kind::Float:
            case Kind::Int: {
                // label + value
                drawIcon(dl, {a.x, a.y}, 30.f * s, o.icon ? o.icon : ICON_FA_SLIDERS, colv(pal::iconDim));
                dl->AddText(fonts().regular, 14.5f * s, {labelX, a.y + 7.f * s}, colv(pal::textDim), o.name.c_str());
                char buf[64];
                if (o.kind == Kind::Float) snprintf(buf, sizeof(buf), o.numFmt, o.f);
                else snprintf(buf, sizeof(buf), "%d", o.i);
                auto vs = textSize(fonts().bold, 13.5f * s, buf);
                dl->AddText(fonts().bold, 13.5f * s, {b.x - 12.f * s - vs.x, a.y + 7.5f * s},
                            colv(lighten(ac, 0.55f)), buf);

                // track
                float tx0 = a.x + 14.f * s, tx1 = b.x - 14.f * s;
                float ty = a.y + 34.f * s;
                float t = o.kind == Kind::Float ? (o.f - o.fmin) / std::max(1e-6f, o.fmax - o.fmin)
                                                : float(o.i - o.imin) / std::max(1, o.imax - o.imin);
                if (held) {
                    float mx = ImGui::GetIO().MousePos.x;
                    t = std::clamp((mx - tx0) / std::max(1.f, tx1 - tx0), 0.f, 1.f);
                    if (o.kind == Kind::Float) {
                        float nv = o.fmin + t * (o.fmax - o.fmin);
                        if (nv != o.f) { o.f = nv; changed = true; if (o.onChange) o.onChange(o); }
                    } else {
                        int nv = o.imin + static_cast<int>(std::round(t * (o.imax - o.imin)));
                        if (nv != o.i) { o.i = nv; changed = true; if (o.onChange) o.onChange(o); }
                        t = float(o.i - o.imin) / std::max(1, o.imax - o.imin);
                    }
                }
                if (ImGui::IsItemDeactivated()) o.save();
                if (rightClick) o.resetToDefault();
                t = std::clamp(t, 0.f, 1.f);
                float kx = tx0 + (tx1 - tx0) * t;
                dl->AddRectFilled({tx0, ty - 2.f * s}, {tx1, ty + 2.f * s}, col(1, 1, 1, 0.10f), 3.f * s);
                int v0 = dl->VtxBuffer.Size;
                dl->AddRectFilled({tx0, ty - 2.f * s}, {kx, ty + 2.f * s}, colv(ac), 3.f * s);
                int v1 = dl->VtxBuffer.Size;
                ImGui::ShadeVertsLinearColorGradientKeepAlpha(dl, v0, v1, {tx0, ty}, {tx1, ty},
                                                              colv(mix(ac, {0, 0, 0, 1}, 0.25f)),
                                                              colv(lighten(ac, 0.45f)));
                dl->AddCircleFilled({kx, ty}, (held ? 7.5f : 6.5f) * s, colv(lighten(ac, 0.25f), 0.35f), 20);
                dl->AddCircleFilled({kx, ty}, 5.f * s, col(1, 1, 1, 1), 20);
                break;
            }
            case Kind::Text: {
                drawIcon(dl, {a.x, a.y}, 28.f * s, o.icon ? o.icon : ICON_FA_PEN, colv(pal::iconDim));
                dl->AddText(fonts().regular, 14.5f * s, {labelX, a.y + 6.f * s}, colv(pal::textDim), o.name.c_str());
                ImGui::SetCursorScreenPos({a.x + 10.f * s, a.y + 28.f * s});
                ImGui::PushFont(fonts().regular, 14.f * s);
                ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {8 * s, 5 * s});
                ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8 * s);
                ImGui::SetNextItemWidth(b.x - a.x - 20.f * s);
                if (ImGui::InputText("##text", &o.text)) {
                    changed = true;
                    if (o.onChange) o.onChange(o);
                }
                if (ImGui::IsItemDeactivatedAfterEdit()) o.save();
                ImGui::PopStyleVar(2);
                ImGui::PopFont();
                break;
            }
        }

        if (o.canHaveKeybind()) drawChildrenPopup(o);
        if (o.kind == Kind::Color) drawColorPopup(o);

        ImGui::PopID();
        ImGui::SetCursorScreenPos({start.x, b.y + 3.f * s});
        ImGui::Dummy({width, 0});
        return changed;
    }

    // ------------------------------------------------------------ windows

    static constexpr float WIN_W = 236.f;
    static constexpr float HEADER_H = 46.f;
    static constexpr float GAP = 10.f;

    static float estimateHeight(Window const& w) {
        float h = HEADER_H + 8.f;
        if (w.collapsed) return h;
        h += 20.f;
        if (w.id == "prism") h += 44.f;
        for (auto const& sec : w.sections) {
            if (!sec.title.empty()) h += SECTION_H;
            for (auto* o : sec.options) h += rowHeight(*o) + 3.f;
        }
        return h;
    }

    static void computeDefaultLayout(ImVec2 display) {
        auto& wins = Registry::get().windows();
        float s = S();
        float W = WIN_W * s, gap = GAP * s, margin = 14.f * s;
        int cols = std::max(1, static_cast<int>((display.x - margin) / (W + gap)));
        std::vector<float> colY(cols, margin);
        for (auto& w : wins) {
            int c = static_cast<int>(std::min_element(colY.begin(), colY.end()) - colY.begin());
            float x = margin + c * (W + gap);
            float y = colY[c];
            w.nx = x / display.x;
            w.ny = y / display.y;
            colY[c] += estimateHeight(w) * s + gap;
        }
    }

    static void drawSearchBar(float width) {
        float s = S();
        auto* dl = ImGui::GetWindowDrawList();
        ImVec2 p = ImGui::GetCursorScreenPos();
        ImVec2 a = {p.x + 10.f * s, p.y};
        ImVec2 b = {p.x + width - 10.f * s, p.y + 34.f * s};
        dl->AddRectFilled(a, b, col(0.f, 0.03f, 0.08f, 0.45f), 10.f * s);
        dl->AddRect(a, b, colv(accent(), 0.35f), 10.f * s, 0, 1.f * s);
        auto is = textSize(fonts().regular, 13.f * s, ICON_FA_MAGNIFYING_GLASS);
        dl->AddText(fonts().regular, 13.f * s, {a.x + 12.f * s, a.y + (34.f * s - is.y) * 0.5f},
                    colv(pal::textMuted), ICON_FA_MAGNIFYING_GLASS);
        ImGui::SetCursorScreenPos({a.x + 32.f * s, a.y + 5.f * s});
        ImGui::PushFont(fonts().regular, 14.5f * s);
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4{0, 0, 0, 0});
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4{0, 0, 0, 0});
        ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4{0, 0, 0, 0});
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {4 * s, 4 * s});
        ImGui::SetNextItemWidth(b.x - a.x - 40.f * s);
        ImGui::InputTextWithHint("##search", "Buscar...", &s_search);
        ImGui::PopStyleVar();
        ImGui::PopStyleColor(3);
        ImGui::PopFont();
        ImGui::SetCursorScreenPos({p.x, b.y + 8.f * s});
        ImGui::Dummy({width, 0});
    }

    static void drawWindow(Window& w, ImVec2 display, bool forcePos) {
        float s = S();
        float W = WIN_W * s;
        auto& io = ImGui::GetIO();

        // hide windows without matches while searching (but keep the main one)
        if (!s_search.empty() && w.id != "prism") {
            bool any = false;
            for (auto const& sec : w.sections)
                for (auto* o : sec.options)
                    if (matchesSearch(*o)) { any = true; break; }
            if (!any) return;
        }

        ImGui::SetNextWindowPos({w.nx * display.x, w.ny * display.y}, forcePos ? ImGuiCond_Always : ImGuiCond_Appearing);
        auto flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar |
                     ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoCollapse |
                     ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_AlwaysAutoResize |
                     ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoNav;

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0, 0});
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {0, 0});
        if (!ImGui::Begin(("##prism_" + w.id).c_str(), nullptr, flags)) {
            ImGui::End();
            ImGui::PopStyleVar(2);
            return;
        }

        auto* dl = ImGui::GetWindowDrawList();
        dl->ChannelsSplit(2);
        dl->ChannelsSetCurrent(1);

        ImVec2 origin = ImGui::GetCursorScreenPos();

        // ---- header card
        float hh = HEADER_H * s;
        ImVec2 ha = origin, hb = {origin.x + W, origin.y + hh};
        ImGui::InvisibleButton("##header", {W, hh});
        bool hHovered = ImGui::IsItemHovered();
        if (ImGui::IsItemActivated()) s_dragged[w.id] = false;
        if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left, 2.f)) {
            s_dragged[w.id] = true;
            auto pos = ImGui::GetWindowPos();
            ImGui::SetWindowPos({pos.x + io.MouseDelta.x, pos.y + io.MouseDelta.y});
        }
        if (ImGui::IsItemDeactivated() && !s_dragged[w.id]) {
            w.collapsed = !w.collapsed;
        }

        float& chev = s_chevron[w.id];
        chev = approach(chev, w.collapsed ? 1.f : 0.f, 16.f);

        if (w.icon) {
            auto is = textSize(fonts().bold, 15.f * s, w.icon);
            dl->AddText(fonts().bold, 15.f * s, {ha.x + 16.f * s, ha.y + (hh - is.y) * 0.5f},
                        colv(lighten(accent(), 0.5f)), w.icon);
        }
        auto ts = textSize(fonts().bold, 17.f * s, w.title.c_str());
        dl->AddText(fonts().bold, 17.f * s, {ha.x + (w.icon ? 40.f : 18.f) * s, ha.y + (hh - ts.y) * 0.5f},
                    colv(pal::text), w.title.c_str());
        {
            // chevron (rotates when collapsed)
            ImVec2 c = {hb.x - 22.f * s, ha.y + hh * 0.5f};
            float ang = -chev * 1.5707963f;
            float r = 4.5f * s;
            auto rot = [&](float x, float y) {
                return ImVec2{c.x + x * std::cos(ang) - y * std::sin(ang), c.y + x * std::sin(ang) + y * std::cos(ang)};
            };
            ImU32 cc = hHovered ? colv(pal::text) : colv(pal::textDim);
            dl->AddLine(rot(-r, -r * 0.5f), rot(0, r * 0.5f), cc, 2.f * s);
            dl->AddLine(rot(0, r * 0.5f), rot(r, -r * 0.5f), cc, 2.f * s);
        }

        ImGui::Dummy({W, 8.f * s});

        // ---- body card
        ImVec2 ba = ImGui::GetCursorScreenPos();
        ImVec2 bb = ba;
        bool hasBody = !w.collapsed;
        if (hasBody) {
            ImGui::Dummy({W, 10.f * s});
            if (w.id == "prism") drawSearchBar(W);

            for (auto& sec : w.sections) {
                bool anyVisible = false;
                for (auto* o : sec.options) if (matchesSearch(*o)) { anyVisible = true; break; }
                if (!anyVisible) continue;

                if (!sec.title.empty()) {
                    ImVec2 p = ImGui::GetCursorScreenPos();
                    float x = p.x + 18.f * s;
                    if (sec.icon) {
                        auto is = textSize(fonts().regular, 13.f * s, sec.icon);
                        dl->AddText(fonts().regular, 13.f * s, {x, p.y + (SECTION_H * s - is.y) * 0.5f},
                                    colv(pal::textMuted), sec.icon);
                        x += 22.f * s;
                    }
                    auto st = textSize(fonts().regular, 14.f * s, sec.title.c_str());
                    dl->AddText(fonts().regular, 14.f * s, {x, p.y + (SECTION_H * s - st.y) * 0.5f},
                                colv(pal::textDim), sec.title.c_str());
                    ImGui::Dummy({W, SECTION_H * s});
                }
                for (auto* o : sec.options) {
                    drawRow(*o, W, false);
                }
            }
            ImGui::Dummy({W, 8.f * s});
            bb = {ba.x + W, ImGui::GetCursorScreenPos().y};
        }

        // ---- backgrounds (drawn behind the content)
        dl->ChannelsSetCurrent(0);
        glassPanel(dl, ha, hb, 14.f * s, pal::headerTop, pal::headerBottom, 0.55f);
        if (hasBody) {
            glassPanel(dl, ba, bb, 16.f * s, pal::panelTop, pal::panelBottom, 0.45f);
        }
        dl->ChannelsMerge();

        // remember position (normalized)
        auto pos = ImGui::GetWindowPos();
        if (display.x > 0 && display.y > 0) {
            w.nx = pos.x / display.x;
            w.ny = pos.y / display.y;
        }

        ImGui::End();
        ImGui::PopStyleVar(2);
    }

    // ------------------------------------------------------------ frame

    void frame() {
        auto& io = ImGui::GetIO();
        updateScale();

        {
            static auto& lockCursor = opt("universal.lock-cursor");
            auto* pl = PlayLayer::get();
            win32::lockCursor(lockCursor.on && pl && !pl->m_isPaused && !pl->m_hasCompletedLevel && !s_open);
        }

        // fade
        float& alpha = menuAlpha();
        alpha = approach(alpha, s_open ? 1.f : 0.f, 14.f);
        if (!s_open && alpha < 0.01f) alpha = 0.f;

        // the HUD is always drawn (in the background list, under the menu)
        drawHud(ImGui::GetBackgroundDrawList());

        if (alpha <= 0.f) return;

        ImVec2 display = io.DisplaySize;
        bool displayChanged = display.x != s_lastDisplay.x || display.y != s_lastDisplay.y;
        s_lastDisplay = display;

        auto& wins = Registry::get().windows();
        bool needsLayout = s_layoutReset;
        for (auto& w : wins) if (w.nx < 0 || w.ny < 0) needsLayout = true;
        if (needsLayout) {
            computeDefaultLayout(display);
            Registry::get().saveLayout();
        }
        bool forcePos = needsLayout || displayChanged;
        s_layoutReset = false;

        // dim the game behind the menu
        static auto& dim = opt("menu.dim");
        if (dim.on) {
            auto* bg = ImGui::GetBackgroundDrawList();
            int v0 = bg->VtxBuffer.Size;
            bg->AddRectFilled({0, 0}, display, col(0.01f, 0.03f, 0.08f, 0.50f));
            int v1 = bg->VtxBuffer.Size;
            ImGui::ShadeVertsLinearColorGradientKeepAlpha(bg, v0, v1, {0, 0}, {0, display.y},
                                                          col(0.02f, 0.05f, 0.12f, 1.f),
                                                          col(0.00f, 0.01f, 0.04f, 1.f));
        }

        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);
        ImGui::PushFont(fonts().regular, 15.f * S());
        for (auto& w : wins) {
            drawWindow(w, display, forcePos);
        }
        ImGui::PopFont();
        ImGui::PopStyleVar();
    }
}
