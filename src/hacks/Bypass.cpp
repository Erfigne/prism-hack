// Bypass + Creator windows

#include <Geode/Geode.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/GameStatsManager.hpp>
#include <Geode/modify/CCTextInputNode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/EditLevelLayer.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/SliderTouchLogic.hpp>

#include "../core/Options.hpp"

using namespace geode::prelude;
using prism::opt;

// ---------------------------------------------------------------- unlocks

class $modify(PrismGameManager, GameManager) {
    bool isIconUnlocked(int id, IconType type) {
        static auto& unlock = opt("bypass.unlock-icons");
        if (unlock.on) return true;
        return GameManager::isIconUnlocked(id, type);
    }

    bool isColorUnlocked(int id, UnlockType type) {
        static auto& unlock = opt("bypass.unlock-icons");
        if (unlock.on) return true;
        return GameManager::isColorUnlocked(id, type);
    }
};

class $modify(PrismGameStatsManager, GameStatsManager) {
    bool isItemUnlocked(UnlockType type, int id) {
        static auto& unlock = opt("bypass.unlock-items");
        if (unlock.on) return true;
        return GameStatsManager::isItemUnlocked(type, id);
    }
};

// ---------------------------------------------------------------- text inputs

class $modify(PrismTextInput, CCTextInputNode) {
    bool onTextFieldInsertText(CCTextFieldTTF* sender, char const* text, int len, enumKeyCodes keys) {
        static auto& charFilter = opt("bypass.char-filter");
        static auto& textLength = opt("bypass.text-length");

        if (charFilter.on) {
            static std::string const all = [] {
                std::string s;
                for (int c = 32; c < 127; c++) s += static_cast<char>(c);
                return s;
            }();
            m_allowedChars = all;
        }
        if (textLength.on) {
            m_maxLabelLength = 9999;
        }
        return CCTextInputNode::onTextFieldInsertText(sender, text, len, keys);
    }
};

// ---------------------------------------------------------------- sliders

class $modify(PrismSliderLogic, SliderTouchLogic) {
    void ccTouchMoved(CCTouch* touch, CCEvent* event) {
        SliderTouchLogic::ccTouchMoved(touch, event);

        static auto& sliderLimit = opt("bypass.slider-limit");
        if (!sliderLimit.on || !m_thumb || m_rotated || !m_activateThumb) return;

        // move the thumb past the ends of the bar and notify with the new value
        float x = this->convertTouchToNodeSpace(touch).x;
        m_thumb->setPositionX(x);
        m_thumb->activate();
    }
};

// ---------------------------------------------------------------- creator

class $modify(PrismLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        static auto& copyHack = opt("creator.copy-hack");
        if (copyHack.on && level) {
            // 1 = free to copy
            level->m_password = 1;
        }
        return LevelInfoLayer::init(level, challenge);
    }
};

class $modify(PrismEditLevelLayer, EditLevelLayer) {
    bool init(GJGameLevel* level) {
        static auto& verify = opt("creator.verify-hack");
        static auto& noCMark = opt("creator.no-c-mark");
        if (level) {
            if (verify.on) {
                level->m_isVerified = 1;
                level->m_isVerifiedRaw = true;
            }
            if (noCMark.on) {
                level->m_originalLevel = 0;
            }
        }
        return EditLevelLayer::init(level);
    }
};

class $modify(PrismEditorUI, EditorUI) {
    void onPlaytest(CCObject* sender) {
        EditorUI::onPlaytest(sender);
        static auto& hideUI = opt("creator.hide-ui");
        if (hideUI.on) this->showUI(false);
    }

    void onStopPlaytest(CCObject* sender) {
        EditorUI::onStopPlaytest(sender);
        static auto& hideUI = opt("creator.hide-ui");
        if (hideUI.on) this->showUI(true);
    }

    void constrainGameLayerPosition(float x, float y) {
        static auto& freeScroll = opt("creator.free-scroll");
        if (freeScroll.on) return;
        EditorUI::constrainGameLayerPosition(x, y);
    }
};
