#include <Geode/Geode.hpp>
#include <imgui-cocos.hpp>

#include "core/Options.hpp"
#include "ui/Menu.hpp"
#include "ui/Theme.hpp"

using namespace geode::prelude;

namespace prism {
    void applyFpsBypass();
}
namespace prism::startpos {
    bool step(int dir);
}
namespace prism::win32 {
    void setHighPriority(bool high);
}
namespace prism::stepper {
    void requestStep();
}

// gameplay keys (StartPos Switcher, Frame Stepper); returns true if the key was used
static bool runGameplayKeys(enumKeyCodes key) {
    if (!PlayLayer::get()) return false;

    static auto& sp = prism::opt("level.startpos-switcher");
    static auto& spKeys = prism::opt("level.startpos-keys");
    if (sp.on) {
        auto prev = spKeys.i == 1 ? KEY_Left : KEY_Q;
        auto next = spKeys.i == 1 ? KEY_Right : KEY_E;
        if (key == prev) return prism::startpos::step(-1);
        if (key == next) return prism::startpos::step(1);
    }

    static auto& stepper = prism::opt("level.frame-stepper");
    static auto& stepKey = prism::opt("level.frame-stepper-key");
    if (stepper.active()) {
        enumKeyCodes k = stepKey.i == 1 ? KEY_V : stepKey.i == 2 ? KEY_Right : KEY_C;
        if (key == k) {
            prism::stepper::requestStep();
            return true;
        }
    }
    return false;
}

static enumKeyCodes menuKey() {
    static auto& key = prism::opt("menu.key");
    switch (key.i) {
        case 1: return KEY_Insert;
        case 2: return KEY_F1;
        case 3: return KEY_RightShift;
        case 4: return KEY_Home;
        default: return KEY_Tab;
    }
}

// runs the options bound to `key`; returns true if any was triggered
static bool runKeybinds(enumKeyCodes key) {
    static auto& disableInEditor = prism::opt("keybinds.disable-editor");
    if (disableInEditor.on && LevelEditorLayer::get()) return false;

    bool any = false;
    for (auto& o : prism::Registry::get().all()) {
        if (o.keybind == 0 || o.keybind != static_cast<int>(key)) continue;
        any = true;
        if (o.kind == prism::Kind::Toggle) {
            o.on = !o.on;
            o.changed();
            Notification::create(fmt::format("{}: {}", o.name, o.on ? "ON" : "OFF"), NotificationIcon::None, 0.6f)
                ->show();
        } else if (o.kind == prism::Kind::Button && o.onPress) {
            o.onPress();
        }
    }
    return any;
}

$on_mod(Loaded) {
    // build every option (and load their saved values)
    prism::Registry::get();

    // wait until the game (and its OpenGL context) is running before touching ImGui
    Loader::get()->queueInMainThread([] {
        ImGuiCocos::get()
            .setup([] {
                prism::ui::applyStyle();
                prism::ui::loadFonts();
            })
            .draw([] {
                prism::ui::frame();
            });

        // ImGui stays visible all the time (it also draws the status labels);
        // the menu itself has its own open/closed state.
        ImGuiCocos::get().setVisible(true);
        ImGuiCocos::get().setInputMode(ImGuiCocos::InputMode::Default);

        prism::applyFpsBypass();
        if (prism::opt("universal.thread-priority").on) prism::win32::setHighPriority(true);
    });
}

$execute {
    KeyboardInputEvent().listen([](KeyboardInputData& data) -> bool {
        if (data.action != KeyboardInputData::Action::Press) return false;
        auto key = data.key;

        // assigning a keybind from the menu
        if (prism::ui::isCapturingKeybind()) {
            if (key == KEY_Escape) prism::ui::cancelKeybindCapture();
            else prism::ui::finishKeybindCapture(static_cast<int>(key));
            return true;
        }

        // don't react to keys while typing in a text box of the menu
        if (ImGuiCocos::get().isInitialized() && ImGui::GetIO().WantTextInput) return false;

        // Escape closes the menu
        if (key == KEY_Escape && prism::ui::isMenuOpen()) {
            prism::ui::setMenuOpen(false);
            return true;
        }
        if (key == menuKey()) {
            prism::ui::toggleMenu();
            return true;
        }
        if (!prism::ui::isMenuOpen() && runGameplayKeys(key)) return true;
        return runKeybinds(key);
    }, -100).leak(); // run before the ImGui input listener, which eats keys while the menu is open
}
