#include "Vanta.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace {
    float rnd(float a, float b) { return a + (b - a) * (rand() / (float)RAND_MAX); }

    struct P { float x, y, vx, vy, r, ph, life; int layer; };
    struct Ripple { float x, y, age; };

    class VantaBackground : public CCNode {
        std::string m_type;
        CCDrawNode* m_draw = nullptr;
        CCSize m_ws;
        std::vector<P> m_ps;
        std::vector<Ripple> m_rip;
        float m_t = 0.f, m_flash = 0.f, m_nextBolt = 5.f;

        void spawn(P& p, bool initial) {
            float W = m_ws.width, H = m_ws.height;
            p.ph = rnd(0.f, 6.28f);
            p.layer = 1 + rand() % 3;
            if (m_type == "Summer") {
                p.r = rnd(20.f, 40.f); p.x = rnd(-50.f, W); p.y = rnd(H * 0.5f, H * 0.92f);
                p.vx = rnd(5.f, 14.f) * (p.r / 30.f);
            } else if (m_type == "Winter") {
                p.r = 0.8f + p.layer * 0.9f; p.x = rnd(0.f, W);
                p.y = initial ? rnd(0.f, H) : H + 10.f;
                p.vy = -(25.f + p.layer * 22.f); p.vx = rnd(-8.f, 8.f);
            } else if (m_type == "Fire") {
                p.r = rnd(1.f, 3.2f); p.x = rnd(0.f, W);
                p.life = initial ? rnd(0.1f, 1.f) : 1.f;
                p.y = initial ? rnd(0.f, H * 0.8f) : -5.f;
                p.vy = rnd(40.f, 110.f); p.vx = rnd(-15.f, 15.f);
            } else if (m_type == "Spring") {
                p.r = rnd(3.f, 6.5f); p.x = rnd(-50.f, W);
                p.y = initial ? rnd(0.f, H) : H + 10.f;
                p.vy = -rnd(22.f, 45.f); p.vx = rnd(10.f, 30.f);
            } else if (m_type == "Rain") {
                p.r = 0.4f + 0.3f * p.layer; p.x = rnd(-100.f, W + 100.f);
                p.y = initial ? rnd(0.f, H) : H + 20.f;
                p.vy = -(500.f + p.layer * 250.f); p.vx = -(120.f + p.layer * 40.f);
                p.life = rnd(0.f, H * 0.18f); // floor height where the drop lands
            }
        }

        bool initBg(std::string const& type) {
            if (!CCNode::init()) return false;
            m_type = type;
            m_ws = CCDirector::get()->getWinSize();
            setContentSize(m_ws);

            if (type == "Custom") {
                auto path = Mod::get()->getSettingValue<std::filesystem::path>("custom-image");
                if (path.empty() || !std::filesystem::exists(path)) return false;
                auto spr = CCSprite::create(path.string().c_str());
                if (!spr) return false;
                auto cs = spr->getContentSize();
                spr->setScale(std::max(m_ws.width / cs.width, m_ws.height / cs.height));
                spr->setPosition(m_ws / 2);
                addChild(spr);
                return true;
            }

            ccColor4B top, bottom;
            int count = 0;
            if (type == "Summer")      { top = {64, 140, 242, 255};  bottom = {204, 230, 255, 255}; count = 7; }
            else if (type == "Winter") { top = {13, 26, 64, 255};    bottom = {140, 178, 217, 255}; count = 170; }
            else if (type == "Fire")   { top = {26, 0, 0, 255};      bottom = {242, 77, 5, 255};    count = 100; }
            else if (type == "Spring") { top = {153, 217, 255, 255}; bottom = {217, 255, 204, 255}; count = 70; }
            else if (type == "Rain")   { top = {30, 36, 51, 255};    bottom = {89, 102, 122, 255};  count = 240; }
            else return false;

            addChild(CCLayerGradient::create(top, bottom), 0);
            m_draw = CCDrawNode::create();
            addChild(m_draw, 1);

            m_ps.resize(count);
            for (auto& p : m_ps) spawn(p, true);
            scheduleUpdate();
            return true;
        }

    public:
        static VantaBackground* create(std::string const& type) {
            auto r = new VantaBackground();
            if (r->initBg(type)) { r->autorelease(); return r; }
            delete r;
            return nullptr;
        }

        void update(float dt) override {
            if (!m_draw) return;
            dt = std::min(dt, 0.05f);
            m_t += dt;
            m_draw->clear();
            float W = m_ws.width, H = m_ws.height;
            ccColor4F clear = ccc4f(0, 0, 0, 0);

            if (m_type == "Summer") {
                CCPoint sun = ccp(W * 0.82f, H * 0.82f);
                float pulse = 1.f + 0.03f * sinf(m_t * 0.8f);
                for (int i = 6; i >= 1; --i)
                    m_draw->drawDot(sun, (30 + i * 16) * pulse, ccc4f(1, 0.93f, 0.6f, 0.07f));
                m_draw->drawDot(sun, 30 * pulse, ccc4f(1, 1, 0.88f, 1));
                for (auto& p : m_ps) {
                    p.x += p.vx * dt;
                    if (p.x > W + p.r * 5) p.x = -p.r * 5;
                    for (int k = 0; k < 5; ++k)
                        m_draw->drawDot(ccp(p.x + k * p.r * 0.7f, p.y + sinf(k * 1.7f + p.ph) * p.r * 0.25f),
                                        p.r * (k % 2 ? 0.8f : 1.f), ccc4f(1, 1, 1, 0.8f));
                }
            } else if (m_type == "Winter") {
                m_draw->drawDot(ccp(W * 0.15f, H * 0.82f), 46, ccc4f(0.8f, 0.88f, 1, 0.10f));
                m_draw->drawDot(ccp(W * 0.15f, H * 0.82f), 26, ccc4f(0.95f, 0.97f, 1, 0.95f));
                for (auto& p : m_ps) {
                    p.y += p.vy * dt;
                    p.x += (p.vx + sinf(m_t * 0.9f + p.ph) * 14.f) * dt;
                    if (p.y < -5.f) spawn(p, false);
                    if (p.x < -5.f) p.x = W + 5.f;
                    if (p.x > W + 5.f) p.x = -5.f;
                    m_draw->drawDot(ccp(p.x, p.y), p.r, ccc4f(1, 1, 1, 0.35f + 0.2f * p.layer));
                }
            } else if (m_type == "Fire") {
                for (float x = 0; x <= W; x += 50.f)
                    m_draw->drawDot(ccp(x, -10), 80.f + 25.f * sinf(m_t * 5.f + x * 0.1f), ccc4f(1, 0.4f, 0, 0.10f));
                for (auto& p : m_ps) {
                    p.life -= dt * 0.25f;
                    p.y += p.vy * dt;
                    p.x += (p.vx + sinf(m_t * 3.f + p.ph) * 20.f) * dt;
                    if (p.life <= 0.f || p.y > H) { spawn(p, false); continue; }
                    m_draw->drawDot(ccp(p.x, p.y), p.r * 3.f, ccc4f(1, 0.3f, 0, 0.12f * p.life));
                    m_draw->drawDot(ccp(p.x, p.y), p.r * (0.5f + p.life), ccc4f(1, 0.35f + 0.55f * p.life, 0.05f, p.life));
                }
            } else if (m_type == "Spring") {
                for (int i = 0; i < 4; ++i) {
                    float a = W * (0.05f + 0.18f * i);
                    CCPoint v[3] = { ccp(a, H + 10), ccp(a + 70, H + 10), ccp(a + W * 0.3f, -10) };
                    m_draw->drawPolygon(v, 3, ccc4f(1, 1, 0.85f, 0.05f + 0.03f * sinf(m_t * 0.6f + i)), 0, clear);
                }
                for (auto& p : m_ps) {
                    p.y += p.vy * dt;
                    p.x += (p.vx + sinf(m_t * 0.8f + p.ph) * 18.f) * dt;
                    if (p.y < -10.f || p.x > W + 20.f) { spawn(p, false); if (p.y < H) p.y = H + 10.f; }
                    float ang = m_t * 1.2f + p.ph;
                    float flutter = 0.35f + 0.65f * fabsf(cosf(m_t + p.ph));
                    float c = cosf(ang), s = sinf(ang);
                    CCPoint loc[4] = { ccp(p.r, 0), ccp(0, p.r * 0.5f * flutter), ccp(-p.r, 0), ccp(0, -p.r * 0.5f * flutter) };
                    CCPoint v[4];
                    for (int k = 0; k < 4; ++k)
                        v[k] = ccp(p.x + loc[k].x * c - loc[k].y * s, p.y + loc[k].x * s + loc[k].y * c);
                    m_draw->drawPolygon(v, 4, ccc4f(1, 0.72f, 0.8f, 0.85f), 0, clear);
                }
            } else if (m_type == "Rain") {
                for (auto& p : m_ps) {
                    p.x += p.vx * dt;
                    p.y += p.vy * dt;
                    if (p.y < p.life) {
                        if (p.layer == 3 && m_rip.size() < 40) m_rip.push_back({p.x, p.life, 0.f});
                        spawn(p, false);
                        continue;
                    }
                    m_draw->drawSegment(ccp(p.x, p.y), ccp(p.x - p.vx * 0.025f, p.y - p.vy * 0.025f),
                                        p.r, ccc4f(0.8f, 0.85f, 1, 0.25f + 0.12f * p.layer));
                }
                for (size_t i = 0; i < m_rip.size();) {
                    auto& r = m_rip[i];
                    r.age += dt;
                    if (r.age > 0.6f) { m_rip.erase(m_rip.begin() + i); continue; }
                    m_draw->drawCircle(ccp(r.x, r.y), r.age * 40.f, clear, 1,
                                       ccc4f(0.8f, 0.85f, 1, 0.5f * (1.f - r.age / 0.6f)), 20);
                    ++i;
                }
                m_nextBolt -= dt;
                if (m_nextBolt <= 0.f) { m_flash = 1.f; m_nextBolt = rnd(4.f, 11.f); }
                if (m_flash > 0.f) {
                    float f = m_flash * (0.6f + 0.4f * sinf(m_flash * 40.f));
                    m_draw->drawRect(ccp(0, 0), ccp(W, H), ccc4f(0.9f, 0.93f, 1, 0.45f * f), 0, clear);
                    m_flash = std::max(0.f, m_flash - dt * 3.5f);
                }
            }
        }
    };
}

namespace vanta {
    void applyBackground(CCNode* parent, CCNode* original, int z) {
        if (!parent) return;
        if (auto old = parent->getChildByID("vanta-bg")) old->removeFromParent();
        auto name = Mod::get()->getSettingValue<std::string>("background");
        VantaBackground* bg = name == "None" ? nullptr : VantaBackground::create(name);
        if (!bg) { if (original) original->setVisible(true); return; }
        bg->setID("vanta-bg");
        parent->addChild(bg, z);
        if (original) original->setVisible(false);
    }

    void refreshBackgrounds() {
        auto scene = CCDirector::get()->getRunningScene();
        if (!scene) return;
        if (auto menu = scene->getChildByType<MenuLayer>(0))
            applyBackground(menu, menu->getChildByID("main-menu-bg"), -100);
    }
}
