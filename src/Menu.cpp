#include "Menu.hpp"
#include "Vanta.hpp"

class VantaMenu : public Popup<> {
protected:
    bool setup() override {
        this->setTitle("VantaVersion1-Menu");

        struct Row { char const* key; char const* name; };
        static Row const rows[] = {
            {"noclip", "Noclip"},
            {"lbl-acc", "Noclip Accuracy"},
            {"lbl-deaths", "Noclip Deaths"},
            {"lbl-cps", "CPS"},
            {"lbl-fps", "FPS"},
            {"lbl-attempts", "Attempts"},
            {"lbl-best", "Best Run"},
            {"lbl-cheat", "Cheat Indicator"},
            {"unlock", "Unlock Icons"},
            {"no-death-fx", "No Orbs After Death"},
        };

        float cx = m_size.width / 2, cy = m_size.height / 2;
        for (int i = 0; i < 10; ++i) {
            int col = i / 5, row = i % 5;
            float x = 18.f + col * 190.f;
            float y = m_size.height - 62.f - row * 30.f;

            auto lbl = CCLabelBMFont::create(rows[i].name, "bigFont.fnt");
            lbl->setScale(0.42f);
            lbl->setAnchorPoint({0.f, 0.5f});
            m_mainLayer->addChildAtPosition(lbl, Anchor::Center, ccp(x - cx, y - cy));

            char const* key = rows[i].key;
            auto tog = CCMenuItemExt::createTogglerWithStandardSprites(0.55f, [key](CCMenuItemToggler* t) {
                vanta::setFlag(key, !t->isToggled());
            });
            tog->toggle(vanta::flag(key));
            m_buttonMenu->addChildAtPosition(tog, Anchor::Center, ccp(x + 150.f - cx, y - cy));
        }

        float by = 30.f - cy;

        // Macro bot mode: Off -> Record -> Play
        static char const* names[] = {"Off", "Record", "Play"};
        int mode = Mod::get()->getSavedValue<int>("macro-mode", 0);
        auto macroSpr = ButtonSprite::create(fmt::format("Macro: {}", names[mode]).c_str());
        macroSpr->setScale(0.6f);
        auto macroBtn = CCMenuItemExt::createSpriteExtra(macroSpr, [macroSpr](CCMenuItemSpriteExtra*) {
            int m = (Mod::get()->getSavedValue<int>("macro-mode", 0) + 1) % 3;
            Mod::get()->setSavedValue<int>("macro-mode", m);
            macroSpr->setString(fmt::format("Macro: {}", names[m]).c_str());
        });
        m_buttonMenu->addChildAtPosition(macroBtn, Anchor::Center, ccp(-125.f, by));

        // Background selector
        auto bgSpr = ButtonSprite::create(fmt::format("BG: {}", Mod::get()->getSettingValue<std::string>("background")).c_str());
        bgSpr->setScale(0.6f);
        auto bgBtn = CCMenuItemExt::createSpriteExtra(bgSpr, [bgSpr](CCMenuItemSpriteExtra*) {
            static std::vector<std::string> const list = {"None", "Summer", "Winter", "Fire", "Spring", "Rain", "Custom"};
            auto cur = Mod::get()->getSettingValue<std::string>("background");
            size_t idx = 0;
            for (size_t i = 0; i < list.size(); ++i) if (list[i] == cur) idx = i;
            auto next = list[(idx + 1) % list.size()];
            Mod::get()->setSettingValue<std::string>("background", next);
            bgSpr->setString(fmt::format("BG: {}", next).c_str());
            vanta::refreshBackgrounds();
        });
        m_buttonMenu->addChildAtPosition(bgBtn, Anchor::Center, ccp(0.f, by));

        // Opens Geode settings (Hide Menu, custom image picker)
        auto setSpr = ButtonSprite::create("Settings");
        setSpr->setScale(0.6f);
        auto setBtn = CCMenuItemExt::createSpriteExtra(setSpr, [](CCMenuItemSpriteExtra*) {
            openSettingsPopup(Mod::get());
        });
        m_buttonMenu->addChildAtPosition(setBtn, Anchor::Center, ccp(125.f, by));
        return true;
    }

public:
    static VantaMenu* create() {
        auto r = new VantaMenu();
        if (r->initAnchored(380.f, 260.f)) { r->autorelease(); return r; }
        delete r;
        return nullptr;
    }
};

void openVantaMenu() {
    if (auto m = VantaMenu::create()) m->show();
}
