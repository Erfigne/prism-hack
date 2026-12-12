// Cosmetic + Wave Trail windows

#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/HardStreak.hpp>
#include <Geode/modify/GameObject.hpp>

#include "../core/Options.hpp"

using namespace geode::prelude;
using prism::opt;

class $modify(PrismPlayerCosmetic, PlayerObject) {
    struct Fields {
        bool rgbApplied = false;
        ccColor3B origCol1 = {255, 255, 255};
        ccColor3B origCol2 = {255, 255, 255};
        bool trailHidden = false;
        bool waveHidden = false;
        bool trailColored = false;
        ccColor3B origTrailCol = {255, 255, 255};
    };

    void playDeathEffect() {
        static auto& noDeath = opt("cosmetic.no-death-effect");
        if (noDeath.on) return;
        PlayerObject::playDeathEffect();
    }

    void playSpawnEffect() {
        static auto& noFlash = opt("cosmetic.no-respawn-flash");
        if (noFlash.on) return;
        PlayerObject::playSpawnEffect();
    }

    void toggleGhostEffect(GhostType type) {
        static auto& noGhost = opt("cosmetic.no-ghost-trail");
        PlayerObject::toggleGhostEffect(noGhost.on ? GhostType::Disabled : type);
    }

    void update(float dt) {
        PlayerObject::update(dt);

        auto f = m_fields.self();
        bool isP2 = false;
        if (auto* pl = PlayLayer::get()) isP2 = pl->m_player2 == this;

        // ---- RGB icons
        static auto& rgb = opt("cosmetic.rgb-icons");
        static auto& rgbSpeed = opt("cosmetic.rgb-speed");
        static auto& rgbSat = opt("cosmetic.rgb-sat");
        if (rgb.on) {
            if (!f->rgbApplied) {
                f->origCol1 = m_playerColor1;
                f->origCol2 = m_playerColor2;
                f->rgbApplied = true;
            }
            float t = static_cast<float>(prism::now());
            float off = isP2 ? 0.5f : 0.f;
            this->setColor(prism::rainbow(t, rgbSpeed.f, rgbSat.f, off));
            this->setSecondColor(prism::rainbow(t, rgbSpeed.f, rgbSat.f, off + 0.5f));
        } else if (f->rgbApplied) {
            f->rgbApplied = false;
            this->setColor(f->origCol1);
            this->setSecondColor(f->origCol2);
        }

        // ---- regular trail
        static auto& noTrail = opt("cosmetic.no-trail");
        static auto& trailColor = opt("cosmetic.trail-color");
        static auto& trailColorValue = opt("cosmetic.trail-color-value");
        if (m_regularTrail) {
            if (noTrail.on) {
                m_regularTrail->setVisible(false);
                f->trailHidden = true;
            } else if (f->trailHidden) {
                m_regularTrail->setVisible(true);
                f->trailHidden = false;
            }

            if (trailColor.on) {
                if (!f->trailColored) {
                    f->origTrailCol = m_regularTrail->getColor();
                    f->trailColored = true;
                }
                m_regularTrail->setColor(trailColorValue.color3B());
            } else if (f->trailColored) {
                m_regularTrail->setColor(f->origTrailCol);
                f->trailColored = false;
            }
        }

        // ---- fire effects
        static auto& noRobotFire = opt("cosmetic.no-robot-fire");
        static auto& noSwingFire = opt("cosmetic.no-swing-fire");
        static auto& noDashFire = opt("cosmetic.no-dash-fire");
        if (noRobotFire.on && m_robotFire) m_robotFire->setVisible(false);
        if (noSwingFire.on) {
            if (m_swingFireTop) m_swingFireTop->setVisible(false);
            if (m_swingFireMiddle) m_swingFireMiddle->setVisible(false);
            if (m_swingFireBottom) m_swingFireBottom->setVisible(false);
        }
        if (noDashFire.on && m_dashFireSprite) m_dashFireSprite->setVisible(false);

        // ---- wave trail visibility
        static auto& hideWave = opt("wave.hide");
        if (m_waveTrail) {
            if (hideWave.on) {
                m_waveTrail->setVisible(false);
                f->waveHidden = true;
            } else if (f->waveHidden) {
                m_waveTrail->setVisible(true);
                f->waveHidden = false;
            }
        }
    }
};

class $modify(PrismHardStreak, HardStreak) {
    struct Fields {
        bool blendChanged = false;
        ccBlendFunc origBlend = {GL_SRC_ALPHA, GL_ONE};
    };

    void updateStroke(float dt) {
        static auto& custom = opt("wave.custom-color");
        static auto& color = opt("wave.color");
        static auto& rainbow = opt("wave.rainbow");
        static auto& rbSpeed = opt("wave.rainbow-speed");
        static auto& rbSat = opt("wave.rainbow-sat");
        static auto& solid = opt("wave.solid");
        static auto& noPulse = opt("wave.no-pulse");
        static auto& width = opt("wave.width");
        static auto& opacity = opt("wave.opacity");

        if (rainbow.on) {
            this->setColor(prism::rainbow(static_cast<float>(prism::now()), rbSpeed.f, rbSat.f));
        } else if (custom.on) {
            this->setColor(color.color3B());
        }

        if (opacity.f < 0.999f) {
            this->setOpacity(static_cast<GLubyte>(std::clamp(opacity.f, 0.f, 1.f) * 255.f));
        }

        auto f = m_fields.self();
        bool oldSolid = m_isSolid;
        if (solid.on) {
            if (!f->blendChanged) {
                f->origBlend = this->getBlendFunc();
                f->blendChanged = true;
            }
            m_isSolid = true;
            this->setBlendFunc({GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA});
        } else if (f->blendChanged) {
            this->setBlendFunc(f->origBlend);
            f->blendChanged = false;
        }

        float oldSize = m_waveSize;
        float oldPulse = m_pulseSize;
        if (noPulse.on) m_pulseSize = 1.2f;
        if (std::abs(width.f - 1.f) > 0.001f) m_waveSize = oldSize * width.f;

        HardStreak::updateStroke(dt);

        m_waveSize = oldSize;
        if (noPulse.on) m_pulseSize = oldPulse;
        if (solid.on) m_isSolid = oldSolid;
    }
};

class $modify(PrismGameObject, GameObject) {
    void addGlow(std::string frame) {
        static auto& noGlow = opt("cosmetic.no-glow");
        if (noGlow.on) return;
        GameObject::addGlow(frame);
    }
};
