// Level window: noclip, safe mode, jump hack, auto clicker, hitboxes, percentage...

#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/GJGameLevel.hpp>
#include <Geode/modify/PauseLayer.hpp>

#include "../core/Options.hpp"
#include "../core/State.hpp"

using namespace geode::prelude;
using prism::opt;

namespace prism {
    void optimOnLevelExit();
}
namespace prism::replay {
    void onAttemptStart();
    void onCheckpointStored(CheckpointObject* cp);
    void onCheckpointLoaded(CheckpointObject* cp);
    void onLevelExit();
    void onTickBegin(GJBaseGameLayer* layer);
    void onTickEnd();
    bool onButton(bool down, int button, bool p1);
    void onLevelComplete();
}
namespace prism::startpos {
    void clear();
    void add(StartPosObject* obj);
    void sortAndSync(PlayLayer* pl);
}

// ---------------------------------------------------------------- PlayLayer

class $modify(PrismPlayLayer, PlayLayer) {
    struct Fields {
        bool hitboxesWereOn = false;
        bool instantCompleted = false;
        int topApplied = -1;
        int origZ1 = 0;
        int origZ2 = 0;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        prism::startpos::clear();
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
        prism::startpos::sortAndSync(this);

        prism::state::resetSession();
        prism::state::stats().inLevel = true;

        static auto& safePopup = opt("safety.safe-mode-popup");
        if (safePopup.on && prism::safeModeActive()) {
            Notification::create("Safe Mode activo: no se guardará el progreso", NotificationIcon::Info)->show();
        }

        static auto& forcePlat = opt("level.force-platformer");
        if (forcePlat.active() && !m_isPlatformer) {
            if (m_levelSettings) m_levelSettings->m_platformerMode = true;
            m_isPlatformer = true;
            if (m_player1) m_player1->togglePlatformerMode(true);
            if (m_player2) m_player2->togglePlatformerMode(true);
            if (m_uiLayer) m_uiLayer->togglePlatformerMode(true);
        }
        return true;
    }

    void addObject(GameObject* object) {
        static auto& layout = opt("level.show-layout");
        if (layout.on && object && object->m_isDecoration) object->m_isHide = true;
        PlayLayer::addObject(object);
        if (object && object->m_objectID == 31) {
            if (auto* sp = typeinfo_cast<StartPosObject*>(object)) prism::startpos::add(sp);
        }
    }

    void onQuit() {
        prism::startpos::clear();
        prism::replay::onLevelExit();
        prism::state::stats().inLevel = false;
        PlayLayer::onQuit();
        prism::optimOnLevelExit();
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        prism::state::resetAttempt();
        prism::replay::onAttemptStart();
        m_fields->instantCompleted = false;
    }

    void storeCheckpoint(CheckpointObject* checkpoint) {
        PlayLayer::storeCheckpoint(checkpoint);
        prism::replay::onCheckpointStored(checkpoint);
    }

    void loadFromCheckpoint(CheckpointObject* checkpoint) {
        PlayLayer::loadFromCheckpoint(checkpoint);
        prism::replay::onCheckpointLoaded(checkpoint);
    }

    void updateAttempts() {
        PlayLayer::updateAttempts();
        static auto& total = opt("cosmetic.total-attempts");
        if (total.on && m_attemptLabel && m_level) {
            auto text = fmt::format("Attempt {}", m_level->m_attempts.value());
            m_attemptLabel->setString(text.c_str());
        }
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        static auto& noclip = opt("level.noclip");
        static auto& p1 = opt("level.noclip-p1");
        static auto& p2 = opt("level.noclip-p2");

        // the anticheat spike must always go through
        static auto& limits = opt("level.noclip-limits");
        static auto& limitAcc = opt("level.noclip-limit-acc");
        static auto& limitDeaths = opt("level.noclip-limit-deaths");

        if (noclip.active() && object != m_anticheatSpike) {
            bool isP1 = player == m_player1;
            if ((isP1 && p1.on) || (!isP1 && p2.on)) {
                auto& st = prism::state::stats();
                if (!st.diedThisFrame) {
                    st.diedThisFrame = true;
                    st.deathFrames++;
                }
                // count a "death" only once per contact streak
                double t = prism::now();
                if (t - st.lastNoclipDeath > 0.25) st.noclipDeaths++;
                st.lastNoclipDeath = t;

                bool exceeded = false;
                if (limits.on) {
                    double acc = st.frames > 0 ? 100.0 * (1.0 - double(st.deathFrames) / double(st.frames)) : 100.0;
                    if (limitAcc.f > 0.f && acc < limitAcc.f) exceeded = true;
                    if (limitDeaths.i > 0 && st.noclipDeaths > limitDeaths.i) exceeded = true;
                }
                if (!exceeded) return;
            }
        }

        static auto& respawn = opt("level.respawn-time");
        static auto& respawnValue = opt("level.respawn-time-value");
        if (respawn.on) {
            float old = m_gameState.m_respawnTime;
            m_gameState.m_respawnTime = std::max(0.f, respawnValue.f);
            PlayLayer::destroyPlayer(player, object);
            m_gameState.m_respawnTime = old;
        } else {
            PlayLayer::destroyPlayer(player, object);
        }

        if (object != m_anticheatSpike && player && player->m_isDead && !m_isPracticeMode) {
            auto& st = prism::state::stats();
            st.bestRun = std::max(st.bestRun, this->getCurrentPercent());
        }
    }

    void updateTestModeLabel() {
        static auto& hideTestmode = opt("status.hide-testmode");
        if (hideTestmode.on) return;
        PlayLayer::updateTestModeLabel();
    }

    void showNewBest(bool newReward, int orbs, int diamonds, bool demonKey, bool noRetry, bool noTitle) {
        static auto& noNewBest = opt("cosmetic.no-new-best");
        if (noNewBest.on) return;
        PlayLayer::showNewBest(newReward, orbs, diamonds, demonKey, noRetry, noTitle);
    }

    void levelComplete() {
        if (prism::safeModeActive()) {
            // test mode completes the level without saving anything
            bool old = m_isTestMode;
            m_isTestMode = true;
            PlayLayer::levelComplete();
            m_isTestMode = old;
            return;
        }
        PlayLayer::levelComplete();
        prism::state::stats().bestRun = 100.f;
        prism::replay::onLevelComplete();
    }

    void updateProgressbar() {
        PlayLayer::updateProgressbar();

        static auto& accurate = opt("level.accurate-percent");
        static auto& decimals = opt("level.accurate-percent-decimals");
        if (accurate.on && m_percentageLabel && !m_isPlatformer) {
            auto text = fmt::format("{:.{}f}%", this->getCurrentPercent(), std::clamp(decimals.i, 1, 5));
            m_percentageLabel->setString(text.c_str());
        }
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        auto& st = prism::state::stats();
        if (!m_player1 || !m_player1->m_isDead) st.frames++;
        st.diedThisFrame = false;

        static auto& instant = opt("level.instant-complete");
        if (instant.active() && !m_fields->instantCompleted && !m_hasCompletedLevel && !m_isPaused) {
            m_fields->instantCompleted = true;
            this->levelComplete();
        }

        // ---- hitboxes
        static auto& hitboxes = opt("level.hitboxes");
        static auto& onDeath = opt("level.hitboxes-on-death");
        bool dead = m_player1 && m_player1->m_isDead;
        bool wantHitboxes = hitboxes.active() || (onDeath.on && dead);
        if (wantHitboxes && m_debugDrawNode) {
            m_debugDrawNode->setVisible(true);
            if (!m_isDebugDrawEnabled) this->updateDebugDraw();
            m_fields->hitboxesWereOn = true;
        } else if (m_fields->hitboxesWereOn) {
            m_fields->hitboxesWereOn = false;
            this->updateDebugDrawSettings();
            if (!m_isDebugDrawEnabled && m_debugDrawNode) m_debugDrawNode->clear();
        }

        // ---- visuals that GD keeps resetting
        static auto& hidePlayer = opt("level.hide-player");
        static bool playerHidden = false;
        if (hidePlayer.on) {
            if (m_player1) m_player1->setVisible(false);
            if (m_player2) m_player2->setVisible(false);
            playerHidden = true;
        } else if (playerHidden) {
            if (m_player1) m_player1->setVisible(true);
            if (m_player2 && m_gameState.m_isDualMode) m_player2->setVisible(true);
            playerHidden = false;
        }

        static auto& hidePause = opt("cosmetic.hide-pause-btn");
        static bool pauseHidden = false;
        if (m_uiLayer && m_uiLayer->m_pauseBtn) {
            if (hidePause.on) {
                m_uiLayer->m_pauseBtn->setVisible(false);
                pauseHidden = true;
            } else if (pauseHidden) {
                m_uiLayer->m_pauseBtn->setVisible(true);
                pauseHidden = false;
            }
        }

        static auto& onTop = opt("cosmetic.player-on-top");
        if (static_cast<int>(onTop.on) != m_fields->topApplied) {
            bool first = m_fields->topApplied == -1;
            m_fields->topApplied = onTop.on;
            if (first) {
                if (m_player1) m_fields->origZ1 = m_player1->getZOrder();
                if (m_player2) m_fields->origZ2 = m_player2->getZOrder();
            }
            if (m_player1 && m_player1->getParent())
                m_player1->getParent()->reorderChild(m_player1, onTop.on ? 9999 : m_fields->origZ1);
            if (m_player2 && m_player2->getParent())
                m_player2->getParent()->reorderChild(m_player2, onTop.on ? 9998 : m_fields->origZ2);
        }

        static auto& hideAttempts = opt("cosmetic.hide-attempts");
        if (hideAttempts.on && m_attemptLabel) m_attemptLabel->setVisible(false);
    }
};

// ------------------------------------------------------------ GJBaseGameLayer

class $modify(PrismBaseGameLayer, GJBaseGameLayer) {
    struct Fields {
        float clickTimer = 0.f;
        bool clickDown = false;
    };

    void handleButton(bool down, int button, bool isPlayer1) {
        if (PlayLayer::get() == static_cast<GJBaseGameLayer*>(this) &&
            !prism::replay::onButton(down, button, isPlayer1)) {
            return; // real clicks are ignored while a replay plays
        }
        if (down) prism::state::registerClick();
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        bool inLevel = PlayLayer::get() == static_cast<GJBaseGameLayer*>(this);
        if (inLevel) prism::replay::onTickBegin(this);
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
        if (inLevel) prism::replay::onTickEnd();

        static auto& clicker = opt("level.auto-clicker");
        static auto& cps = opt("level.auto-clicker-cps");
        static auto& p2 = opt("level.auto-clicker-p2");
        if (!clicker.active() || PlayLayer::get() != static_cast<GJBaseGameLayer*>(this)) return;

        m_fields->clickTimer += dt;
        float interval = 1.f / (std::max(1, cps.i) * 2.f);
        if (m_fields->clickTimer >= interval) {
            m_fields->clickTimer = 0.f;
            m_fields->clickDown = !m_fields->clickDown;
            bool down = m_fields->clickDown;
            this->handleButton(down, 1, true);
            if (p2.on) this->handleButton(down, 1, false);
        }
    }

    void updateDebugDraw() {
        static auto& hitboxes = opt("level.hitboxes");
        static auto& onDeath = opt("level.hitboxes-on-death");
        bool dead = m_player1 && m_player1->m_isDead;
        if ((hitboxes.active() || (onDeath.on && dead)) && PlayLayer::get() == static_cast<GJBaseGameLayer*>(this)) {
            bool old = m_isDebugDrawEnabled;
            m_isDebugDrawEnabled = true;
            GJBaseGameLayer::updateDebugDraw();
            m_isDebugDrawEnabled = old;
            return;
        }
        GJBaseGameLayer::updateDebugDraw();
    }

    void toggleFlipped(bool flip, bool noEffects) {
        static auto& noMirror = opt("cosmetic.no-mirror");
        if (noMirror.on) return;
        GJBaseGameLayer::toggleFlipped(flip, noEffects);
    }

    void lightningFlash(CCPoint from, CCPoint to, ccColor3B color, float lineWidth, float duration,
                        int displacement, bool flash, float opacity) {
        static auto& noLightning = opt("cosmetic.no-portal-lightning");
        if (noLightning.on) return;
        GJBaseGameLayer::lightningFlash(from, to, color, lineWidth, duration, displacement, flash, opacity);
    }

    void shakeCamera(float duration, float strength, float interval) {
        static auto& noShake = opt("cosmetic.no-shake");
        if (noShake.on) return;
        GJBaseGameLayer::shakeCamera(duration, strength, interval);
    }
};

// ---------------------------------------------------------------- PlayerObject

class $modify(PrismPlayerLevel, PlayerObject) {
    bool pushButton(PlayerButton button) {
        static auto& jumpHack = opt("level.jump-hack");
        if (jumpHack.active() && button == PlayerButton::Jump && PlayLayer::get()) {
            m_isOnGround = true;
        }
        return PlayerObject::pushButton(button);
    }
};

// ---------------------------------------------------------------- Safe mode

class $modify(PrismGameLevel, GJGameLevel) {
    void savePercentage(int percent, bool isPracticeMode, int clicks, int attempts, bool isChkValid) {
        if (prism::safeModeActive()) return;
        GJGameLevel::savePercentage(percent, isPracticeMode, clicks, attempts, isChkValid);
    }
};

// ---------------------------------------------------------------- PauseLayer

// set right before re-calling a hooked function from a popup callback,
// so the hook lets it through instead of asking again
static bool s_skipConfirm = false;

class $modify(PrismPauseLayer, PauseLayer) {
    void customSetup() {
        static auto& levelEdit = opt("creator.level-edit");
        auto* pl = PlayLayer::get();
        if (levelEdit.on && pl && pl->m_level && pl->m_level->m_levelType != GJLevelType::Editor) {
            // the edit button only appears for local levels
            auto old = pl->m_level->m_levelType;
            pl->m_level->m_levelType = GJLevelType::Editor;
            PauseLayer::customSetup();
            pl->m_level->m_levelType = old;
        } else {
            PauseLayer::customSetup();
        }
        static auto& hideMenu = opt("cosmetic.hide-pause-menu");
        if (hideMenu.on) this->setVisible(false);
    }

    void onNormalMode(CCObject* sender) {
        static auto& confirm = opt("level.confirm-normal");
        if (!confirm.on || s_skipConfirm) {
            s_skipConfirm = false;
            return PauseLayer::onNormalMode(sender);
        }
        Ref<PauseLayer> self = this;
        createQuickPopup("Modo normal", "¿Salir del <cg>modo práctica</c>?", "Cancelar", "Salir",
                         [self, sender](FLAlertLayer*, bool yes) {
                             if (!yes) return;
                             s_skipConfirm = true;
                             self->onNormalMode(sender);
                         });
    }

    void onPracticeMode(CCObject* sender) {
        static auto& confirm = opt("level.confirm-practice");
        if (!confirm.on || s_skipConfirm) {
            s_skipConfirm = false;
            return PauseLayer::onPracticeMode(sender);
        }
        Ref<PauseLayer> self = this;
        createQuickPopup("Modo práctica", "¿Entrar en <cg>modo práctica</c>?", "Cancelar", "Entrar",
                         [self, sender](FLAlertLayer*, bool yes) {
                             if (!yes) return;
                             s_skipConfirm = true;
                             self->onPracticeMode(sender);
                         });
    }

    void onQuit(CCObject* sender) {
        static auto& confirm = opt("level.confirm-exit");
        if (!confirm.on || s_skipConfirm) {
            s_skipConfirm = false;
            return PauseLayer::onQuit(sender);
        }
        Ref<PauseLayer> self = this;
        createQuickPopup("Salir", "¿Seguro que quieres <cr>salir</c> del nivel?", "Cancelar", "Salir",
                         [self, sender](FLAlertLayer*, bool yes) {
                             if (!yes) return;
                             s_skipConfirm = true;
                             self->onQuit(sender);
                         });
    }

    void onRestart(CCObject* sender) {
        static auto& confirm = opt("level.confirm-restart");
        if (!confirm.on || s_skipConfirm) {
            s_skipConfirm = false;
            return PauseLayer::onRestart(sender);
        }
        Ref<PauseLayer> self = this;
        createQuickPopup("Reiniciar", "¿Seguro que quieres <cy>reiniciar</c> el nivel?", "Cancelar", "Reiniciar",
                         [self, sender](FLAlertLayer*, bool yes) {
                             if (!yes) return;
                             s_skipConfirm = true;
                             self->onRestart(sender);
                         });
    }
};
