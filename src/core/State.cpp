#include "State.hpp"
#include "Options.hpp"

namespace prism::state {

    LevelStats& stats() {
        static LevelStats s;
        return s;
    }

    static std::deque<double>& clicks() {
        static std::deque<double> c;
        return c;
    }

    void registerClick() {
        clicks().push_back(prism::now());
    }

    int clicksPerSecond() {
        auto& c = clicks();
        double t = prism::now();
        while (!c.empty() && t - c.front() > 1.0) c.pop_front();
        return static_cast<int>(c.size());
    }

    void resetAttempt() {
        auto& s = stats();
        s.noclipDeaths = 0;
        s.frames = 0;
        s.deathFrames = 0;
        s.diedThisFrame = false;
    }

    void resetSession() {
        auto& s = stats();
        resetAttempt();
        s.sessionStart = prism::now();
        s.bestRun = 0.f;
        s.lastNoclipDeath = -100.0;
    }
}
