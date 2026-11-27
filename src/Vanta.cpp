#include "Vanta.hpp"
#include <filesystem>
#include <fstream>

namespace vanta {
    static std::filesystem::path macroPath(GJGameLevel* level) {
        auto dir = Mod::get()->getSaveDir() / "macros";
        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
        return dir / (std::to_string(level->m_levelID.value()) + ".vmacro");
    }

    void saveMacro(GJGameLevel* level) {
        if (!level) return;
        auto& s = S();
        if (s.mode != MacroMode::Record || s.macro.empty()) return;
        std::ofstream out(macroPath(level));
        for (auto const& i : s.macro)
            out << i.frame << ' ' << (int)i.down << ' ' << i.button << ' ' << (int)i.p1 << '\n';
    }

    void loadMacro(GJGameLevel* level) {
        auto& s = S();
        s.macro.clear();
        s.playIdx = 0;
        if (!level) return;
        std::ifstream in(macroPath(level));
        int f, d, b, p;
        while (in >> f >> d >> b >> p) s.macro.push_back({f, d != 0, b, p != 0});
    }
}
