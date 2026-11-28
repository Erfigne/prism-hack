// Display window: FPS bypass + speedhack

#include <Geode/Geode.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/GameManager.hpp>

#include "../core/Options.hpp"

using namespace geode::prelude;
using prism::opt;

namespace prism {
    static bool s_fpsApplied = false;

    void applyFpsBypass() {
        auto& enabled = opt("display.fps-bypass");
        auto& fps = opt("display.fps");
        if (enabled.on) {
            double interval = 1.0 / std::clamp(fps.i, 30, 1000);
            CCApplication::sharedApplication()->setAnimationInterval(interval);
            CCDirector::sharedDirector()->setAnimationInterval(interval);
            s_fpsApplied = true;
        } else if (s_fpsApplied) {
            s_fpsApplied = false;
            // let GD put back its own frame rate setting
            if (auto* gm = GameManager::get()) gm->updateCustomFPS();
        }
    }
}

namespace prism {
    void applyFullscreen() {
        static auto& fullscreen = opt("display.fullscreen");
        static auto& borderless = opt("display.borderless");
        bool fs = fullscreen.on || borderless.on;
        bool bl = borderless.on;
        // never inside the ImGui frame: toggling recreates the window and the ImGui context
        Loader::get()->queueInMainThread([fs, bl] {
            if (auto* view = CCEGLView::sharedOpenGLView()) view->toggleFullScreen(fs, bl, true);
        });
    }

    void applyVsync() {
        static auto& vsync = opt("display.vsync");
        CCApplication::sharedApplication()->toggleVerticalSync(vsync.on);
    }
}

class $modify(PrismFpsGameManager, GameManager) {
    void updateCustomFPS() {
        GameManager::updateCustomFPS();
        static auto& enabled = opt("display.fps-bypass");
        if (enabled.on) prism::applyFpsBypass();
    }
};

namespace prism::stepper {
    static int s_pendingSteps = 0;
    static bool s_musicPaused = false;

    void requestStep() { s_pendingSteps++; }

    static void setMusicPaused(bool paused) {
        if (s_musicPaused == paused) return;
        if (auto* engine = FMODAudioEngine::sharedEngine()) {
            if (engine->m_backgroundMusicChannel) engine->m_backgroundMusicChannel->setPaused(paused);
        }
        s_musicPaused = paused;
    }

    // returns the delta to use this frame
    float filter(float dt) {
        static auto& stepper = opt("level.frame-stepper");
        auto* pl = PlayLayer::get();
        bool active = stepper.active() && pl && !pl->m_isPaused && !pl->m_hasCompletedLevel;
        if (!active) {
            s_pendingSteps = 0;
            setMusicPaused(false);
            return dt;
        }
        setMusicPaused(true);
        if (s_pendingSteps > 0) {
            s_pendingSteps--;
            return 1.f / 60.f;
        }
        return 0.f;
    }
}

class $modify(PrismScheduler, CCScheduler) {
    void update(float dt) {
        static auto& enabled = opt("speed.enabled");
        static auto& value = opt("speed.value");
        static auto& audio = opt("speed.audio");
        static auto& shifter = opt("universal.pitch");
        static auto& shifterValue = opt("universal.pitch-value");
        static float appliedPitch = 1.f;

        bool speedOn = enabled.active();
        float speed = speedOn ? std::clamp(value.f, 0.01f, 10.f) : 1.f;
        float pitch = (speedOn && audio.on) ? speed : 1.f;
        if (shifter.on) pitch *= std::clamp(shifterValue.f, 0.1f, 4.f);

        if (pitch != appliedPitch) {
            if (auto* engine = FMODAudioEngine::sharedEngine()) {
                if (engine->m_globalChannel) {
                    engine->m_globalChannel->setPitch(pitch);
                    appliedPitch = pitch;
                }
            }
        }

        CCScheduler::update(prism::stepper::filter(dt) * speed);
    }
};
