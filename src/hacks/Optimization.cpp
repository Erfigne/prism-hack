// Optimization window (Prism extra)

#include <Geode/Geode.hpp>
#include <Geode/modify/CCParticleSystemQuad.hpp>
#include <Geode/modify/ShaderLayer.hpp>
#include <Geode/modify/CCTransitionFade.hpp>
#include <Geode/modify/CCCircleWave.hpp>

#include "../core/Options.hpp"

using namespace geode::prelude;
using prism::opt;

class $modify(PrismParticles, CCParticleSystemQuad) {
    void draw() {
        static auto& noParticles = opt("optim.no-particles");
        if (noParticles.on) return;
        CCParticleSystemQuad::draw();
    }
};

class $modify(PrismShaderLayer, ShaderLayer) {
    void visit() {
        static auto& noShaders = opt("optim.no-shaders");
        if (noShaders.on) {
            // draw the children as a normal layer, skipping the shader pass
            CCLayer::visit();
            return;
        }
        ShaderLayer::visit();
    }
};

class $modify(PrismTransitionFade, CCTransitionFade) {
    static CCTransitionFade* create(float duration, CCScene* scene) {
        static auto& noTransition = opt("optim.no-transition");
        static auto& custom = opt("universal.transition");
        static auto& customTime = opt("universal.transition-time");
        if (noTransition.on) duration = 0.f;
        else if (custom.on) duration = std::max(0.f, customTime.f);
        return CCTransitionFade::create(duration, scene);
    }
};

namespace prism {
    // called from the PlayLayer::onQuit hook in Level.cpp
    void optimOnLevelExit() {
        static auto& freeTextures = opt("optim.free-textures");
        if (!freeTextures.on) return;
        // wait a frame, then drop what isn't used anymore
        Loader::get()->queueInMainThread([] {
            CCTextureCache::sharedTextureCache()->removeUnusedTextures();
        });
    }
}

class $modify(PrismCircleWave, CCCircleWave) {
    void draw() {
        static auto& noCircles = opt("cosmetic.no-circle-effect");
        if (noCircles.on) return;
        CCCircleWave::draw();
    }
};
