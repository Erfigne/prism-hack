#include "Menu.hpp"
#include "Theme.hpp"
#include "IconsFontAwesome6.h"
#include "../core/Options.hpp"
#include "../core/State.hpp"

#include <Geode/Geode.hpp>
#include <imgui_internal.h>

#include <cfloat>
#include <ctime>

using namespace geode::prelude;

namespace prism::replay {
    bool recording();
    bool playing();
    size_t inputCount();
    size_t playIndex();
}
namespace prism::startpos {
    int index();
    int count();
}

namespace prism::ui {

    struct HudLine {
        std::string text;
        ImVec4 dot = {0, 0, 0, 0}; // alpha 0 = no dot
    };

    static std::string formatTime(double seconds) {
        if (seconds < 0) seconds = 0;
        int total = static_cast<int>(seconds);
        int h = total / 3600, m = (total / 60) % 60, sec = total % 60;
        int cs = static_cast<int>((seconds - total) * 100.0);
        if (h > 0) return fmt::format("{}:{:02}:{:02}", h, m, sec);
        return fmt::format("{}:{:02}.{:02}", m, sec, cs);
    }

    void drawHud(ImDrawList* dl) {
        auto* pl = PlayLayer::get();
        auto& st = state::stats();
        if (!pl) return;

        auto& io = ImGui::GetIO();
        ImVec2 display = io.DisplaySize;

        // ---- noclip death flash
        static auto& noclip = opt("level.noclip");
        static auto& flash = opt("level.noclip-flash");
        static auto& flashCol = opt("level.noclip-flash-color");
        if (noclip.active() && flash.on) {
            double since = prism::now() - st.lastNoclipDeath;
            if (since >= 0 && since < 0.35) {
                float k = 1.f - static_cast<float>(since / 0.35);
                dl->AddRectFilled({0, 0}, display,
                                  col(flashCol.col[0], flashCol.col[1], flashCol.col[2], flashCol.col[3] * k, true));
            }
        }

        static auto& hideAll = opt("status.hide");
        static auto& hidePaused = opt("status.hide-paused");
        if (hideAll.on) return;
        if (hidePaused.on && pl->m_isPaused) return;

        // ---- collect lines
        std::vector<HudLine> lines;

        static auto& cheatInd = opt("status.cheat-indicator");
        static auto& fps = opt("status.fps");
        static auto& cps = opt("status.cps");
        static auto& acc = opt("status.noclip-acc");
        static auto& deaths = opt("status.noclip-deaths");
        static auto& attempts = opt("status.attempts");
        static auto& jumps = opt("status.jumps");
        static auto& percent = opt("status.percent");
        static auto& levelTime = opt("status.level-time");
        static auto& sessionTime = opt("status.session-time");
        static auto& clock = opt("status.clock");
        static auto& best = opt("status.best-run");
        static auto& frames = opt("status.frames");
        static auto& position = opt("status.position");
        static auto& velocity = opt("status.velocity");
        static auto& dead = opt("status.dead");
        static auto& replayState = opt("status.replay-state");
        static auto& msg = opt("status.message");
        static auto& msgText = opt("status.message-text");

        if (msg.on && !msgText.text.empty()) lines.push_back({msgText.text});
        if (cheatInd.on) {
            bool cheating = Registry::get().anyCheatActive();
            bool safe = safeModeActive();
            HudLine l;
            if (cheating) {
                l.text = safe ? "Cheats (Safe)" : "Cheats";
                l.dot = safe ? ImVec4{1.f, 0.75f, 0.2f, 1.f} : ImVec4{1.f, 0.25f, 0.3f, 1.f};
            } else {
                l.text = safe ? "Safe Mode" : "Legit";
                l.dot = ImVec4{0.25f, 0.95f, 0.5f, 1.f};
            }
            lines.push_back(l);
        }
        if (fps.on) lines.push_back({fmt::format("{} FPS", static_cast<int>(io.Framerate + 0.5f))});
        if (cps.on) lines.push_back({fmt::format("{} CPS", state::clicksPerSecond())});
        if (best.on) lines.push_back({fmt::format("Best {:.0f}%", st.bestRun)});
        if (acc.on && noclip.active()) {
            double a = st.frames > 0 ? 100.0 * (1.0 - double(st.deathFrames) / double(st.frames)) : 100.0;
            lines.push_back({fmt::format("Accuracy {:.2f}%", a)});
        }
        if (deaths.on && noclip.active()) lines.push_back({fmt::format("Deaths {}", st.noclipDeaths)});
        if (attempts.on) lines.push_back({fmt::format("Attempt {}", pl->m_attempts)});
        if (jumps.on) lines.push_back({fmt::format("Jumps {}", pl->m_jumps)});
        if (percent.on) lines.push_back({fmt::format("{:.2f}%", pl->getCurrentPercent())});
        if (levelTime.on) lines.push_back({formatTime(pl->m_attemptTime)});
        if (sessionTime.on) lines.push_back({"Session " + formatTime(prism::now() - st.sessionStart)});
        if (clock.on) {
            std::time_t t = std::time(nullptr);
            std::tm tm{};
#ifdef GEODE_IS_WINDOWS
            localtime_s(&tm, &t);
#else
            localtime_r(&t, &tm);
#endif
            lines.push_back({fmt::format("{:02}:{:02}:{:02}", tm.tm_hour, tm.tm_min, tm.tm_sec)});
        }
        static auto& spSwitch = opt("level.startpos-switcher");
        static auto& spLabel = opt("level.startpos-label");
        if (spSwitch.on && spLabel.on && startpos::count() > 0) {
            lines.push_back({fmt::format("StartPos {}/{}", startpos::index() + 1, startpos::count())});
        }
        if (frames.on) lines.push_back({fmt::format("Frame {}", st.frames)});
        if (auto* p1 = pl->m_player1) {
            if (position.on) {
                auto pos = p1->getPosition();
                lines.push_back({fmt::format("X {:.1f}  Y {:.1f}", pos.x, pos.y)});
            }
            if (velocity.on) lines.push_back({fmt::format("Vel {:.2f}", p1->m_yVelocity)});
            if (dead.on) {
                HudLine l;
                l.text = p1->m_isDead ? "Dead" : "Alive";
                l.dot = p1->m_isDead ? ImVec4{1.f, 0.25f, 0.3f, 1.f} : ImVec4{0.25f, 0.95f, 0.5f, 1.f};
                lines.push_back(l);
            }
        }
        if (replayState.on) {
            HudLine l;
            if (replay::recording()) {
                l.text = fmt::format("Recording {}", replay::inputCount());
                l.dot = {1.f, 0.25f, 0.3f, 1.f};
            } else if (replay::playing()) {
                l.text = fmt::format("Playing {}/{}", replay::playIndex(), replay::inputCount());
                l.dot = {0.3f, 0.7f, 1.f, 1.f};
            }
            if (!l.text.empty()) lines.push_back(l);
        }

        if (lines.empty()) return;

        // ---- layout
        static auto& corner = opt("status.corner");
        static auto& style = opt("status.style");
        static auto& scale = opt("status.scale");
        static auto& opacity = opt("status.opacity");

        float base = std::clamp(display.y / 1080.f, 0.6f, 2.5f);
        float s = base * scale.f;
        float a = opacity.f;
        float fontSize = 15.f * s;
        float padX = 10.f * s, padY = 5.f * s, gap = 5.f * s, margin = 12.f * s;
        float dotW = 14.f * s;

        bool right = corner.i == 1 || corner.i == 3;
        bool bottom = corner.i == 2 || corner.i == 3;
        bool glass = style.i == 0;

        float lineH = fontSize + padY * 2.f;
        float totalH = lines.size() * lineH + (lines.size() - 1) * gap;
        float y = bottom ? display.y - margin - totalH : margin;

        for (auto& l : lines) {
            auto ts = fonts().bold->CalcTextSizeA(fontSize, FLT_MAX, 0.f, l.text.c_str());
            float w = ts.x + padX * 2.f + (l.dot.w > 0 ? dotW : 0.f);
            float x = right ? display.x - margin - w : margin;
            ImVec2 p0 = {x, y}, p1 = {x + w, y + lineH};

            if (glass) {
                int v0 = dl->VtxBuffer.Size;
                dl->AddRectFilled(p0, p1, col(0.07f, 0.16f, 0.29f, 0.62f * a, true), 9.f * s);
                int v1 = dl->VtxBuffer.Size;
                ImGui::ShadeVertsLinearColorGradientKeepAlpha(dl, v0, v1, p0, {p0.x, p1.y},
                                                              col(0.09f, 0.20f, 0.35f, 1.f, true),
                                                              col(0.04f, 0.10f, 0.19f, 1.f, true));
                auto ac = accent();
                dl->AddRect(p0, p1, col(ac.x, ac.y, ac.z, 0.40f * a, true), 9.f * s, 0, 1.f * s);
            }

            float tx = x + padX;
            if (l.dot.w > 0) {
                ImVec2 c = {tx + 4.f * s, y + lineH * 0.5f};
                dl->AddCircleFilled(c, 6.f * s, col(l.dot.x, l.dot.y, l.dot.z, 0.25f * a, true), 16);
                dl->AddCircleFilled(c, 4.f * s, col(l.dot.x, l.dot.y, l.dot.z, a, true), 16);
                tx += dotW;
            }
            ImVec2 tp = {tx, y + (lineH - ts.y) * 0.5f};
            if (!glass) {
                dl->AddText(fonts().bold, fontSize, {tp.x + 1.5f * s, tp.y + 1.5f * s}, col(0, 0, 0, 0.6f * a, true),
                            l.text.c_str());
            }
            dl->AddText(fonts().bold, fontSize, tp, col(1, 1, 1, a, true), l.text.c_str());
            y += lineH + gap;
        }
    }
}
