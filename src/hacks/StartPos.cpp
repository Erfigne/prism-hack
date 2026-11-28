// StartPos Switcher (Level window)

#include <Geode/Geode.hpp>

#include "../core/Options.hpp"

#include <algorithm>

using namespace geode::prelude;
using prism::opt;

namespace prism::startpos {
    static std::vector<Ref<StartPosObject>> s_list;
    static int s_index = -1; // -1 = level start

    int index() { return s_index; }
    int count() { return static_cast<int>(s_list.size()); }

    void clear() {
        s_list.clear();
        s_index = -1;
    }

    void add(StartPosObject* obj) {
        s_list.push_back(obj);
    }

    void sortAndSync(PlayLayer* pl) {
        std::sort(s_list.begin(), s_list.end(), [](auto const& a, auto const& b) {
            return a->getPositionX() < b->getPositionX();
        });
        s_index = -1;
        for (int i = 0; i < count(); i++) {
            if (s_list[i].data() == pl->m_startPosObject) s_index = i;
        }
    }

    // dir: -1 previous, +1 next
    bool step(int dir) {
        auto* pl = PlayLayer::get();
        if (!pl || s_list.empty() || pl->m_isPaused) return false;

        int n = count();
        int next = s_index + dir;
        if (next < -1) next = n - 1;
        if (next >= n) next = -1;
        s_index = next;

        if (pl->m_isPracticeMode) pl->removeAllCheckpoints();
        pl->m_currentCheckpoint = nullptr;
        pl->m_isTestMode = s_index != -1;
        pl->setStartPosObject(s_index == -1 ? nullptr : s_list[s_index].data());
        pl->resetLevel();
        pl->startMusic();
        return true;
    }
}
