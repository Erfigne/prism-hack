#include "Options.hpp"

#include <chrono>
#include <cmath>

using namespace geode::prelude;

namespace prism {

    // ---------------------------------------------------------------- Option

    static std::string key(Option const& o, char const* suffix) {
        return fmt::format("opt.{}.{}", o.id, suffix);
    }

    ccColor3B Option::color3B() const {
        auto c = [](float v) { return static_cast<GLubyte>(std::clamp(v, 0.f, 1.f) * 255.f + 0.5f); };
        return { c(col[0]), c(col[1]), c(col[2]) };
    }

    ccColor4F Option::color4F() const {
        return { col[0], col[1], col[2], col[3] };
    }

    bool Option::active() const {
        if (!on) return false;
        if (!cheat) return true;
        static auto& disable = opt("safety.disable-cheats");
        return !disable.on;
    }

    void Option::saveKeybind() const {
        Mod::get()->setSavedValue<int>(key(*this, "key"), keybind);
    }

    void Option::load() {
        auto* mod = Mod::get();
        if (canHaveKeybind()) keybind = mod->getSavedValue<int>(key(*this, "key"), 0);
        switch (kind) {
            case Kind::Toggle:
                on = mod->getSavedValue<bool>(key(*this, "on"), defOn);
                break;
            case Kind::Float:
                f = std::clamp(mod->getSavedValue<float>(key(*this, "f"), defF), fmin, fmax);
                break;
            case Kind::Int:
            case Kind::Choice:
                i = std::clamp(mod->getSavedValue<int>(key(*this, "i"), defI), imin, imax);
                break;
            case Kind::Color: {
                for (int k = 0; k < 4; k++) {
                    col[k] = mod->getSavedValue<float>(key(*this, fmt::format("c{}", k).c_str()), defCol[k]);
                }
                break;
            }
            case Kind::Text:
                text = mod->getSavedValue<std::string>(key(*this, "t"), defText);
                break;
            case Kind::Button:
                break;
        }
    }

    void Option::save() const {
        auto* mod = Mod::get();
        switch (kind) {
            case Kind::Toggle: mod->setSavedValue<bool>(key(*this, "on"), on); break;
            case Kind::Float: mod->setSavedValue<float>(key(*this, "f"), f); break;
            case Kind::Int:
            case Kind::Choice: mod->setSavedValue<int>(key(*this, "i"), i); break;
            case Kind::Color:
                for (int k = 0; k < 4; k++) {
                    mod->setSavedValue<float>(key(*this, fmt::format("c{}", k).c_str()), col[k]);
                }
                break;
            case Kind::Text: mod->setSavedValue<std::string>(key(*this, "t"), text); break;
            case Kind::Button: break;
        }
    }

    void Option::changed() {
        this->save();
        if (onChange) onChange(*this);
    }

    void Option::resetToDefault() {
        on = defOn;
        f = defF;
        i = defI;
        for (int k = 0; k < 4; k++) col[k] = defCol[k];
        text = defText;
        this->changed();
    }

    // -------------------------------------------------------------- Registry

    Registry& Registry::get() {
        static Registry reg;
        if (!reg.m_built) {
            reg.m_built = true;
            reg.build();
            reg.loadLayout();
        }
        return reg;
    }

    Option& Registry::make(std::string id) {
        auto& o = m_options.emplace_back();
        o.id = std::move(id);
        if (m_byId.contains(o.id)) {
            log::warn("Duplicated option id: {}", o.id);
        }
        m_byId[o.id] = &o;
        return o;
    }

    Option& Registry::makeChild(Option& parent, std::string id) {
        auto& o = this->make(std::move(id));
        o.parent = &parent;
        parent.children.push_back(&o);
        return o;
    }

    Window& Registry::window(std::string id, std::string title, const char* icon) {
        auto& w = m_windows.emplace_back();
        w.id = std::move(id);
        w.title = std::move(title);
        w.icon = icon;
        return w;
    }

    Section& Registry::section(Window& w, std::string title, const char* icon) {
        auto& s = w.sections.emplace_back();
        s.title = std::move(title);
        s.icon = icon;
        return s;
    }

    Option& Registry::toggle(Section& s, std::string id, std::string name, std::string desc,
                             const char* icon, bool def, bool cheat) {
        auto& o = this->make(std::move(id));
        o.kind = Kind::Toggle;
        o.name = std::move(name);
        o.desc = std::move(desc);
        o.icon = icon;
        o.defOn = def;
        o.cheat = cheat;
        o.load();
        s.options.push_back(&o);
        return o;
    }

    Option& Registry::slider(Section& s, std::string id, std::string name, std::string desc,
                             float def, float min, float max, const char* numFormat, const char* icon) {
        auto& o = this->make(std::move(id));
        o.kind = Kind::Float;
        o.name = std::move(name);
        o.desc = std::move(desc);
        o.icon = icon;
        o.defF = def;
        o.fmin = min;
        o.fmax = max;
        o.numFmt = numFormat;
        o.load();
        s.options.push_back(&o);
        return o;
    }

    Option& Registry::islider(Section& s, std::string id, std::string name, std::string desc,
                              int def, int min, int max, const char* icon) {
        auto& o = this->make(std::move(id));
        o.kind = Kind::Int;
        o.name = std::move(name);
        o.desc = std::move(desc);
        o.icon = icon;
        o.defI = def;
        o.imin = min;
        o.imax = max;
        o.load();
        s.options.push_back(&o);
        return o;
    }

    static void setDefColor(Option& o, ccColor4B def) {
        o.defCol[0] = def.r / 255.f;
        o.defCol[1] = def.g / 255.f;
        o.defCol[2] = def.b / 255.f;
        o.defCol[3] = def.a / 255.f;
    }

    Option& Registry::color(Section& s, std::string id, std::string name, std::string desc,
                            ccColor4B def, const char* icon) {
        auto& o = this->make(std::move(id));
        o.kind = Kind::Color;
        o.name = std::move(name);
        o.desc = std::move(desc);
        o.icon = icon;
        setDefColor(o, def);
        o.load();
        s.options.push_back(&o);
        return o;
    }

    Option& Registry::button(Section& s, std::string id, std::string name, std::string desc,
                             std::function<void()> press, const char* icon) {
        auto& o = this->make(std::move(id));
        o.kind = Kind::Button;
        o.name = std::move(name);
        o.desc = std::move(desc);
        o.icon = icon;
        o.onPress = std::move(press);
        o.load();
        s.options.push_back(&o);
        return o;
    }

    Option& Registry::textInput(Section& s, std::string id, std::string name, std::string desc,
                                std::string def, const char* icon) {
        auto& o = this->make(std::move(id));
        o.kind = Kind::Text;
        o.name = std::move(name);
        o.desc = std::move(desc);
        o.icon = icon;
        o.defText = std::move(def);
        o.load();
        s.options.push_back(&o);
        return o;
    }

    Option& Registry::choice(Section& s, std::string id, std::string name, std::string desc,
                             std::vector<std::string> choices, int def, const char* icon) {
        auto& o = this->make(std::move(id));
        o.kind = Kind::Choice;
        o.name = std::move(name);
        o.desc = std::move(desc);
        o.icon = icon;
        o.choices = std::move(choices);
        o.imin = 0;
        o.imax = std::max<int>(0, static_cast<int>(o.choices.size()) - 1);
        o.defI = def;
        o.load();
        s.options.push_back(&o);
        return o;
    }

    Option& Registry::childToggle(Option& parent, std::string id, std::string name, std::string desc,
                                  bool def, bool cheat) {
        auto& o = this->makeChild(parent, std::move(id));
        o.kind = Kind::Toggle;
        o.name = std::move(name);
        o.desc = std::move(desc);
        o.defOn = def;
        o.cheat = cheat;
        o.load();
        return o;
    }

    Option& Registry::childSlider(Option& parent, std::string id, std::string name, std::string desc,
                                  float def, float min, float max, const char* numFormat) {
        auto& o = this->makeChild(parent, std::move(id));
        o.kind = Kind::Float;
        o.name = std::move(name);
        o.desc = std::move(desc);
        o.defF = def;
        o.fmin = min;
        o.fmax = max;
        o.numFmt = numFormat;
        o.load();
        return o;
    }

    Option& Registry::childInt(Option& parent, std::string id, std::string name, std::string desc,
                               int def, int min, int max) {
        auto& o = this->makeChild(parent, std::move(id));
        o.kind = Kind::Int;
        o.name = std::move(name);
        o.desc = std::move(desc);
        o.defI = def;
        o.imin = min;
        o.imax = max;
        o.load();
        return o;
    }

    Option& Registry::childColor(Option& parent, std::string id, std::string name, std::string desc,
                                 ccColor4B def) {
        auto& o = this->makeChild(parent, std::move(id));
        o.kind = Kind::Color;
        o.name = std::move(name);
        o.desc = std::move(desc);
        setDefColor(o, def);
        o.load();
        return o;
    }

    Option& Registry::childChoice(Option& parent, std::string id, std::string name, std::string desc,
                                  std::vector<std::string> choices, int def) {
        auto& o = this->makeChild(parent, std::move(id));
        o.kind = Kind::Choice;
        o.name = std::move(name);
        o.desc = std::move(desc);
        o.choices = std::move(choices);
        o.imin = 0;
        o.imax = std::max<int>(0, static_cast<int>(o.choices.size()) - 1);
        o.defI = def;
        o.load();
        return o;
    }

    Option& Registry::childText(Option& parent, std::string id, std::string name, std::string desc,
                                std::string def) {
        auto& o = this->makeChild(parent, std::move(id));
        o.kind = Kind::Text;
        o.name = std::move(name);
        o.desc = std::move(desc);
        o.defText = std::move(def);
        o.load();
        return o;
    }

    Option* Registry::find(std::string_view id) {
        auto it = m_byId.find(std::string(id));
        return it == m_byId.end() ? nullptr : it->second;
    }

    void Registry::clearKeybinds() {
        for (auto& o : m_options) {
            if (o.keybind != 0) {
                o.keybind = 0;
                o.saveKeybind();
            }
        }
    }

    bool Registry::anyCheatActive() const {
        static auto& disable = opt("safety.disable-cheats");
        if (disable.on) return false;
        for (auto const& o : m_options) {
            if (!o.cheat || o.kind != Kind::Toggle || !o.on) continue;
            // a cheat child only counts when its parent is enabled too
            if (o.parent && o.parent->kind == Kind::Toggle && !o.parent->on) continue;
            return true;
        }
        return false;
    }

    std::vector<Option const*> Registry::activeCheats() const {
        std::vector<Option const*> out;
        static auto& disable = opt("safety.disable-cheats");
        if (disable.on) return out;
        for (auto const& o : m_options) {
            if (!o.cheat || o.kind != Kind::Toggle || !o.on) continue;
            if (o.parent && o.parent->kind == Kind::Toggle && !o.parent->on) continue;
            out.push_back(&o);
        }
        return out;
    }

    void Registry::saveLayout() {
        auto* mod = Mod::get();
        for (auto const& w : m_windows) {
            mod->setSavedValue<float>(fmt::format("win.{}.x", w.id), w.nx);
            mod->setSavedValue<float>(fmt::format("win.{}.y", w.id), w.ny);
            mod->setSavedValue<bool>(fmt::format("win.{}.collapsed", w.id), w.collapsed);
        }
    }

    void Registry::loadLayout() {
        auto* mod = Mod::get();
        for (auto& w : m_windows) {
            w.nx = mod->getSavedValue<float>(fmt::format("win.{}.x", w.id), -1.f);
            w.ny = mod->getSavedValue<float>(fmt::format("win.{}.y", w.id), -1.f);
            w.collapsed = mod->getSavedValue<bool>(fmt::format("win.{}.collapsed", w.id), false);
        }
    }

    // ------------------------------------------------------------- helpers

    Option& opt(std::string_view id) {
        if (auto* o = Registry::get().find(id)) return *o;
        static Option dummy;
        log::warn("Unknown option id requested: {}", id);
        dummy.on = false;
        return dummy;
    }

    bool safeModeActive() {
        static auto& safe = opt("safety.safe-mode");
        static auto& autoSafe = opt("safety.auto-safe-mode");
        if (safe.on) return true;
        return autoSafe.on && Registry::get().anyCheatActive();
    }

    ccColor3B rainbow(float t, float speed, float sat, float offset) {
        float h = std::fmod(t * speed + offset, 1.f);
        if (h < 0) h += 1.f;
        float s = std::clamp(sat, 0.f, 1.f);
        float v = 1.f;
        float c = v * s;
        float x = c * (1.f - std::fabs(std::fmod(h * 6.f, 2.f) - 1.f));
        float m = v - c;
        float r = 0, g = 0, b = 0;
        switch (static_cast<int>(h * 6.f) % 6) {
            case 0: r = c; g = x; break;
            case 1: r = x; g = c; break;
            case 2: g = c; b = x; break;
            case 3: g = x; b = c; break;
            case 4: r = x; b = c; break;
            default: r = c; b = x; break;
        }
        auto u = [&](float k) { return static_cast<GLubyte>(std::clamp(k + m, 0.f, 1.f) * 255.f); };
        return { u(r), u(g), u(b) };
    }

    double now() {
        using namespace std::chrono;
        static auto start = steady_clock::now();
        return duration<double>(steady_clock::now() - start).count();
    }
}
