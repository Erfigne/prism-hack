#pragma once

#include <Geode/Geode.hpp>

#include <deque>
#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace prism {

    enum class Kind {
        Toggle,   // on/off row
        Float,    // slider
        Int,      // integer slider
        Color,    // color swatch + picker
        Button,   // one-shot action
        Text,     // text input
        Choice,   // pick one of several labels
    };

    struct Option {
        std::string id;
        std::string name;
        std::string desc;
        const char* icon = nullptr;
        Kind kind = Kind::Toggle;
        bool cheat = false;       // counts as a cheat (auto safe mode / indicator)
        int keybind = 0;          // cocos2d::enumKeyCodes, 0 = none (toggles and buttons only)

        // values
        bool on = false;
        float f = 0.f, fmin = 0.f, fmax = 1.f;
        const char* numFmt = "%.2f";
        int i = 0, imin = 0, imax = 100;
        float col[4] = {1.f, 1.f, 1.f, 1.f};
        std::string text;
        std::vector<std::string> choices;

        // defaults (for "reset")
        bool defOn = false;
        float defF = 0.f;
        int defI = 0;
        float defCol[4] = {1.f, 1.f, 1.f, 1.f};
        std::string defText;

        std::vector<Option*> children;
        Option* parent = nullptr;

        std::function<void(Option&)> onChange;
        std::function<void()> onPress;

        // helpers
        bool hasChildren() const { return !children.empty(); }
        bool canHaveKeybind() const { return kind == Kind::Toggle || kind == Kind::Button; }
        // `on`, but cheats are forced off while "Disable Cheats" is enabled
        bool active() const;
        void saveKeybind() const;
        cocos2d::ccColor3B color3B() const;
        cocos2d::ccColor4F color4F() const;

        void load();
        void save() const;
        // call after the value was changed from the UI
        void changed();
        void resetToDefault();
    };

    struct Section {
        std::string title;
        const char* icon = nullptr;
        std::vector<Option*> options;
    };

    struct Window {
        std::string id;
        std::string title;
        const char* icon = nullptr;
        std::deque<Section> sections;
        bool collapsed = false;
        // normalized position (0..1 of the screen), < 0 = not placed yet
        float nx = -1.f, ny = -1.f;
    };

    class Registry {
    public:
        static Registry& get();

        Window& window(std::string id, std::string title, const char* icon);
        Section& section(Window& w, std::string title, const char* icon = nullptr);

        Option& toggle(Section& s, std::string id, std::string name, std::string desc,
                       const char* icon = nullptr, bool def = false, bool cheat = false);
        Option& slider(Section& s, std::string id, std::string name, std::string desc,
                       float def, float min, float max, const char* numFormat = "%.2f",
                       const char* icon = nullptr);
        Option& islider(Section& s, std::string id, std::string name, std::string desc,
                        int def, int min, int max, const char* icon = nullptr);
        Option& color(Section& s, std::string id, std::string name, std::string desc,
                      cocos2d::ccColor4B def, const char* icon = nullptr);
        Option& button(Section& s, std::string id, std::string name, std::string desc,
                       std::function<void()> press, const char* icon = nullptr);
        Option& textInput(Section& s, std::string id, std::string name, std::string desc,
                          std::string def, const char* icon = nullptr);
        Option& choice(Section& s, std::string id, std::string name, std::string desc,
                       std::vector<std::string> choices, int def, const char* icon = nullptr);

        // sub-settings (shown in the gear popup of `parent`)
        Option& childToggle(Option& parent, std::string id, std::string name, std::string desc,
                            bool def = false, bool cheat = false);
        Option& childSlider(Option& parent, std::string id, std::string name, std::string desc,
                            float def, float min, float max, const char* numFormat = "%.2f");
        Option& childInt(Option& parent, std::string id, std::string name, std::string desc,
                         int def, int min, int max);
        Option& childColor(Option& parent, std::string id, std::string name, std::string desc,
                           cocos2d::ccColor4B def);
        Option& childChoice(Option& parent, std::string id, std::string name, std::string desc,
                            std::vector<std::string> choices, int def);
        Option& childText(Option& parent, std::string id, std::string name, std::string desc,
                          std::string def);

        Option* find(std::string_view id);
        std::deque<Window>& windows() { return m_windows; }
        std::deque<Option>& all() { return m_options; }

        bool anyCheatActive() const;
        void clearKeybinds();
        std::vector<Option const*> activeCheats() const;

        void saveLayout();
        void loadLayout();

    private:
        Registry() = default;
        void build();               // defined in Definitions.cpp
        Option& make(std::string id);
        Option& makeChild(Option& parent, std::string id);

        std::deque<Option> m_options;
        std::deque<Window> m_windows;
        std::unordered_map<std::string, Option*> m_byId;
        bool m_built = false;
    };

    // Look up an option by id. Never returns a dangling reference: unknown ids
    // return a dummy option (and log a warning once).
    Option& opt(std::string_view id);

    // true when the safe mode (manual or automatic) is active
    bool safeModeActive();

    // RGB rainbow helper. `t` in seconds, speed in cycles/second.
    cocos2d::ccColor3B rainbow(float t, float speed, float sat = 1.f, float offset = 0.f);
    double now();
}
