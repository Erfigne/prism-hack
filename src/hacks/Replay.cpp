// Replay window: records the clicks of an attempt (per physics tick) and plays them back.
// The hooks that feed this live in Level.cpp; this file only keeps the state and the files.

#include <Geode/Geode.hpp>

#include "../core/Options.hpp"

#include <fstream>
#include <sstream>
#include <unordered_map>

using namespace geode::prelude;

namespace prism::replay {

    struct Input {
        long long tick;
        bool down;
        int button;
        bool p1;
    };

    static std::vector<Input> s_inputs;
    static long long s_tick = 0;
    static size_t s_playIndex = 0;
    static bool s_injecting = false;
    static bool s_checkpointLoaded = false;
    static std::unordered_map<CheckpointObject*, long long> s_checkpointTicks;

    static Option& recordOpt() { static auto& o = opt("replay.record"); return o; }
    static Option& playOpt() { static auto& o = opt("replay.play"); return o; }

    bool recording() { return recordOpt().on && !playOpt().active(); }
    bool playing() { return playOpt().active(); }
    size_t inputCount() { return s_inputs.size(); }
    size_t playIndex() { return s_playIndex; }

    static std::filesystem::path folder() {
        auto dir = Mod::get()->getSaveDir() / "replays";
        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
        return dir;
    }

    static std::filesystem::path currentFile() {
        static auto& name = opt("replay.filename");
        std::string n = name.text.empty() ? "replay" : name.text;
        for (auto& c : n) {
            if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' || c == '>' ||
                c == '|') {
                c = '_';
            }
        }
        return folder() / (n + ".prism");
    }

    // ------------------------------------------------------------ game events

    void onAttemptStart() {
        if (s_checkpointLoaded) {
            s_checkpointLoaded = false;
            return; // tick already restored from the checkpoint
        }
        s_tick = 0;
        s_playIndex = 0;
        if (recording()) s_inputs.clear();
    }

    void onCheckpointStored(CheckpointObject* cp) {
        if (cp) s_checkpointTicks[cp] = s_tick;
    }

    void onCheckpointLoaded(CheckpointObject* cp) {
        auto it = s_checkpointTicks.find(cp);
        if (it == s_checkpointTicks.end()) return;
        s_tick = it->second;
        s_checkpointLoaded = true;
        if (recording()) {
            // drop the inputs made after the checkpoint
            while (!s_inputs.empty() && s_inputs.back().tick >= s_tick) s_inputs.pop_back();
        }
        s_playIndex = 0;
        while (s_playIndex < s_inputs.size() && s_inputs[s_playIndex].tick < s_tick) s_playIndex++;
    }

    void onLevelExit() {
        s_checkpointTicks.clear();
        s_checkpointLoaded = false;
    }

    // called before every physics tick of the PlayLayer
    void onTickBegin(GJBaseGameLayer* layer) {
        if (playing()) {
            s_injecting = true;
            while (s_playIndex < s_inputs.size() && s_inputs[s_playIndex].tick <= s_tick) {
                auto const& in = s_inputs[s_playIndex++];
                layer->handleButton(in.down, in.button, in.p1);
            }
            s_injecting = false;
        }
    }

    void onTickEnd() {
        s_tick++;
    }

    // returns false when the real input must be ignored (during playback)
    bool onButton(bool down, int button, bool p1) {
        if (s_injecting) return true;
        if (playing()) return false;
        if (recording()) s_inputs.push_back({s_tick, down, button, p1});
        return true;
    }

    // ------------------------------------------------------------ files

    bool save(bool notify) {
        auto path = currentFile();
        std::ofstream out(path, std::ios::trunc);
        if (!out) {
            if (notify) Notification::create("No se pudo guardar el replay", NotificationIcon::Error)->show();
            return false;
        }
        out << "prism-replay 1\n";
        for (auto const& in : s_inputs) {
            out << in.tick << ' ' << (in.down ? 1 : 0) << ' ' << in.button << ' ' << (in.p1 ? 1 : 0) << '\n';
        }
        if (notify) {
            Notification::create(fmt::format("Replay guardado ({} inputs)", s_inputs.size()),
                                 NotificationIcon::Success)->show();
        }
        return true;
    }

    void load() {
        auto path = currentFile();
        std::ifstream in(path);
        if (!in) {
            Notification::create("No existe ese replay", NotificationIcon::Error)->show();
            return;
        }
        std::string header;
        std::getline(in, header);
        if (header.rfind("prism-replay", 0) != 0) {
            Notification::create("Archivo de replay no válido", NotificationIcon::Error)->show();
            return;
        }
        std::vector<Input> inputs;
        std::string line;
        while (std::getline(in, line)) {
            std::istringstream ss(line);
            Input i{};
            int down = 0, p1 = 1;
            if (ss >> i.tick >> down >> i.button >> p1) {
                i.down = down != 0;
                i.p1 = p1 != 0;
                inputs.push_back(i);
            }
        }
        s_inputs = std::move(inputs);
        s_playIndex = 0;
        Notification::create(fmt::format("Replay cargado ({} inputs)", s_inputs.size()),
                             NotificationIcon::Success)->show();
    }

    void clear() {
        s_inputs.clear();
        s_playIndex = 0;
        Notification::create("Replay vacío", NotificationIcon::Info)->show();
    }

    void remove() {
        auto path = currentFile();
        std::error_code ec;
        if (std::filesystem::remove(path, ec)) {
            Notification::create("Replay borrado", NotificationIcon::Success)->show();
        } else {
            Notification::create("No existe ese replay", NotificationIcon::Error)->show();
        }
    }

    void openFolder() {
        utils::file::openFolder(folder());
    }

    void onLevelComplete() {
        static auto& autosave = opt("replay.autosave");
        if (autosave.on && recording() && !s_inputs.empty()) save(true);
    }
}
