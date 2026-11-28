#pragma once

#include <deque>

namespace prism::state {

    struct LevelStats {
        int noclipDeaths = 0;      // deaths prevented by noclip this attempt
        long long frames = 0;      // frames played this attempt
        long long deathFrames = 0; // frames where noclip prevented a death
        bool diedThisFrame = false;
        double lastNoclipDeath = -100.0;
        double sessionStart = 0.0;
        float bestRun = 0.f;
        bool inLevel = false;
    };

    LevelStats& stats();

    void registerClick();
    int clicksPerSecond();

    // called when a new attempt starts
    void resetAttempt();
    // called when a level is entered
    void resetSession();
}
