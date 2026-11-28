#pragma once
#include <Geode/Geode.hpp>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <deque>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

using namespace geode::prelude;

namespace vanta {
    struct Input { int frame; bool down; int button; bool p1; };
    enum class MacroMode { Off = 0, Record = 1, Play = 2 };

    struct State {
        MacroMode mode = MacroMode::Off;
        int frame = 0;
        size_t playIdx = 0;
        std::vector<Input> macro;
        bool injecting = false;
        int totalFrames = 0, deadFrames = 0, deaths = 0;
        bool diedThisFrame = false, deathLatch = false;
        std::deque<double> clicks;
        float fps = 60.f;
    };

    inline State& S() { static State s; return s; }

    inline bool defaultOn(std::string_view k) { return k.rfind("lbl-", 0) == 0; }
    inline bool flag(char const* k) { return Mod::get()->getSavedValue<bool>(k, defaultOn(k)); }
    inline void setFlag(char const* k, bool v) { Mod::get()->setSavedValue<bool>(k, v); }

    inline double now() {
        using namespace std::chrono;
        return duration<double>(steady_clock::now().time_since_epoch()).count();
    }

    void saveMacro(GJGameLevel* level);
    void loadMacro(GJGameLevel* level);

    // Background (Background.cpp)
    void applyBackground(CCNode* parent, CCNode* original, int z);
    void refreshBackgrounds();
}
