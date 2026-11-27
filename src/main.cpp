#include "Vanta.hpp"
#include "Menu.hpp"
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/PlayerObject.hpp>

using namespace vanta;

static CCMenuItemSpriteExtra* makeMenuButton() {
    auto spr = CircleButtonSprite::create(CCLabelBMFont::create("V", "bigFont.fnt"));
    auto btn = CCMenuItemExt::createSpriteExtra(spr, [](CCMenuItemSpriteExtra*) { openVantaMenu(); });
    btn->setID("vanta-menu-btn");
    btn->setVisible(!Mod::get()->getSettingValue<bool>("hide-menu"));
    return btn;
}

$execute {
    // "Hide Menu" setting: toggles the button instantly
    listenForSettingChanges<bool>("hide-menu", [](bool hide) {
        if (auto sc = CCDirector::get()->getRunningScene())
            if (auto b = sc->getChildByIDRecursive("vanta-menu-btn")) b->setVisible(!hide);
    });
    listenForSettingChanges<std::string>("background", [](std::string) { refreshBackgrounds(); });
}

class $modify(VantaMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        applyBackground(this, this->getChildByID("main-menu-bg"), -100);
        if (auto menu = this->getChildByID("bottom-menu")) {
            menu->addChild(makeMenuButton());
            menu->updateLayout();
        }
        return true;
    }
};

class $modify(VantaPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        if (auto menu = this->getChildByID("right-button-menu")) {
            menu->addChild(makeMenuButton());
            menu->updateLayout();
        }
    }
};

class $modify(VantaPlayLayer, PlayLayer) {
    struct Fields {
        CCNode* hud = nullptr;
        CCLabelBMFont* lbl[6] = {};
        CCDrawNode* dot = nullptr;
        double lastT = 0.0;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
        auto& s = S();
        s.mode = static_cast<MacroMode>(Mod::get()->getSavedValue<int>("macro-mode", 0));
        s.frame = 0; s.playIdx = 0;
        s.totalFrames = s.deadFrames = s.deaths = 0;
        s.clicks.clear();
        if (s.mode == MacroMode::Play) loadMacro(level);
        else s.macro.clear();

        buildHud();
        if (m_background) applyBackground(this, m_background, -100);
        else applyBackground(this, nullptr, -100);
        return true;
    }

    void buildHud() {
        auto ws = CCDirector::get()->getWinSize();
        auto f = m_fields.self();
        f->hud = CCNode::create();
        f->hud->setID("vanta-hud");
        for (int i = 0; i < 6; ++i) {
            auto l = CCLabelBMFont::create("", "bigFont.fnt");
            l->setScale(0.4f);
            l->setAnchorPoint({0.f, 0.5f});
            l->setOpacity(190);
            f->hud->addChild(l);
            f->lbl[i] = l;
        }
        f->dot = CCDrawNode::create();
        f->hud->addChild(f->dot);
        m_uiLayer->addChild(f->hud, 50);
        f->lastT = now();
        (void)ws;
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        auto& s = S();
        s.frame = 0; s.playIdx = 0;
        s.totalFrames = s.deadFrames = 0;
        if (s.mode == MacroMode::Record) s.macro.clear();
    }

    void destroyPlayer(PlayerObject* player, GameObject* obj) {
        if (flag("noclip") && obj != m_anticheatSpike) {
            S().diedThisFrame = true;
            return;
        }
        PlayLayer::destroyPlayer(player, obj);
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        auto f = m_fields.self();
        if (!f->hud) return;
        auto& s = S();
        auto ws = CCDirector::get()->getWinSize();

        // noclip stats
        s.totalFrames++;
        if (s.diedThisFrame) {
            s.deadFrames++;
            if (!s.deathLatch) { s.deaths++; s.deathLatch = true; }
        } else s.deathLatch = false;
        s.diedThisFrame = false;

        // fps (wall clock, smoothed) + cps (1 second window)
        double t = now();
        double d = t - f->lastT;
        f->lastT = t;
        if (d > 0.0) s.fps = s.fps * 0.92f + (float)(1.0 / d) * 0.08f;
        while (!s.clicks.empty() && t - s.clicks.front() > 1.0) s.clicks.pop_front();

        float acc = s.totalFrames > 0 ? 100.f * (1.f - (float)s.deadFrames / s.totalFrames) : 100.f;
        std::string txt[6] = {
            fmt::format("Accuracy: {:.2f}%", acc),
            fmt::format("Deaths: {}", s.deaths),
            fmt::format("CPS: {}", s.clicks.size()),
            fmt::format("FPS: {}", (int)std::round(s.fps)),
            fmt::format("Attempt: {}", m_attempts),
            fmt::format("Best: {}%", m_level->m_normalPercent.value()),
        };
        char const* keys[6] = {"lbl-acc", "lbl-deaths", "lbl-cps", "lbl-fps", "lbl-attempts", "lbl-best"};

        float y = ws.height - 14.f;
        for (int i = 0; i < 6; ++i) {
            bool on = flag(keys[i]);
            f->lbl[i]->setVisible(on);
            if (!on) continue;
            f->lbl[i]->setString(txt[i].c_str());
            f->lbl[i]->setPosition({24.f, y});
            y -= 13.f;
        }

        // cheat indicator circle: green = clean, red = cheating
        f->dot->clear();
        if (flag("lbl-cheat")) {
            bool cheat = flag("noclip") || s.mode == MacroMode::Play;
            f->dot->drawDot(ccp(12.f, ws.height - 14.f), 5.f,
                            cheat ? ccc4f(1.f, 0.15f, 0.15f, 1.f) : ccc4f(0.2f, 1.f, 0.3f, 1.f));
        }
    }

    void onQuit() {
        saveMacro(m_level);
        PlayLayer::onQuit();
    }

    void levelComplete() {
        saveMacro(m_level);
        PlayLayer::levelComplete();
    }
};

class $modify(VantaBaseGameLayer, GJBaseGameLayer) {
    void processCommands(float dt) {
        auto pl = PlayLayer::get();
        if (pl && static_cast<GJBaseGameLayer*>(pl) == this) {
            auto& s = S();
            if (s.mode == MacroMode::Play) {
                while (s.playIdx < s.macro.size() && s.macro[s.playIdx].frame <= s.frame) {
                    auto const& in = s.macro[s.playIdx++];
                    s.injecting = true;
                    GJBaseGameLayer::handleButton(in.down, in.button, in.p1);
                    s.injecting = false;
                }
            }
            GJBaseGameLayer::processCommands(dt);
            s.frame++;
            return;
        }
        GJBaseGameLayer::processCommands(dt);
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        auto pl = PlayLayer::get();
        if (pl && static_cast<GJBaseGameLayer*>(pl) == this) {
            auto& s = S();
            if (!s.injecting) {
                if (s.mode == MacroMode::Play) return; // ignore real input while replaying
                if (s.mode == MacroMode::Record) s.macro.push_back({s.frame, down, button, isPlayer1});
            }
            if (down) s.clicks.push_back(now());
        }
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }
};

class $modify(VantaGameManager, GameManager) {
    bool isIconUnlocked(int id, IconType type) {
        if (flag("unlock")) return true;
        return GameManager::isIconUnlocked(id, type);
    }
    bool isColorUnlocked(int key, UnlockType type) {
        if (flag("unlock")) return true;
        return GameManager::isColorUnlocked(key, type);
    }
};

// "No Orbs After Death": removes the orb/particle burst when you die
class $modify(VantaPlayerObject, PlayerObject) {
    void playDeathEffect() {
        if (flag("no-death-fx")) return;
        PlayerObject::playDeathEffect();
    }
};
