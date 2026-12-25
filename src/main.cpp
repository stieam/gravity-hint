#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GameLevelOptionsLayer.hpp>
#include <vector>
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

class $modify(GravityHintGameLevelOptionsLayer, GameLevelOptionsLayer) {
    void setupOptions() {
        GameLevelOptionsLayer::setupOptions();

        if (!m_buttonMenu) return;

        auto toggle = CCMenuItemToggler::createWithStandardSprites(
            this,
            menu_selector(GravityHintGameLevelOptionsLayer::onToggleGravityHint),
            1.0f
        );

        bool isEnabled = Mod::get()->getSettingValue<bool>("enabled");
        toggle->toggle(!isEnabled);
        toggle->setPosition({-135.0f, -45.0f});
        m_buttonMenu->addChild(toggle);

        auto label = CCLabelBMFont::create("Disable Gravity Hint", "bigFont.fnt");
        label->setScale(0.45f);
        label->setAnchorPoint({0.0f, 0.5f});
        label->setPosition({-108.0f, -45.0f});
        m_buttonMenu->addChild(label);
    }

    void onToggleGravityHint(CCObject* sender) {
        auto toggle = static_cast<CCMenuItemToggler*>(sender);
        bool disableHint = !toggle->isToggled();
        Mod::get()->setSettingValue<bool>("enabled", !disableHint);
    }
};
class $modify(GravityHintPlayLayer, PlayLayer) {
    struct Fields {
        CCNode* m_container = nullptr;
        CCLabelBMFont* m_currentGravValue = nullptr;
        CCLabelBMFont* m_nextGravValue = nullptr;
        CCSprite* m_nextObjectSprite = nullptr;
        std::vector<GameObject*> m_gravityObjects;
        bool m_objectsCollected = false;
        GameObject* m_lastNextObj = nullptr;
        bool m_lastUpsideDown = false;
        bool m_lastWasHidden = false;
        float m_totalLevelTime = 0.0f;
    };

    bool isGravityChanger(GameObject* obj) {
        if (!obj) return false;
        auto type = obj->m_objectType;
        int id = obj->m_objectID;

        if (id == 1333 || id == 1704 || type == GameObjectType::RedJumpRing || type == GameObjectType::YellowJumpRing || type == GameObjectType::PinkJumpRing) {
            return false;
        }

        return type == GameObjectType::NormalGravityPortal
            || type == GameObjectType::InverseGravityPortal
            || type == GameObjectType::GravityPad
            || type == GameObjectType::GravityRing
            || type == GameObjectType::GreenRing
            || type == GameObjectType::SpiderPad
            || id == 10
            || id == 11
            || id == 2926
            || id == 67
            || id == 84
            || id == 1022
            || id == 1751
            || id == 3004
            || id == 3005;
    }

    bool isObjectHidden(GameObject* obj) {
        if (!obj) return false;
        return obj->m_isHide || obj->m_isGroupDisabled || !obj->isVisible() || obj->getOpacity() < 15;
    }

    void collectGravityObjects() {
        if (m_fields->m_objectsCollected || !m_objects || m_objects->count() == 0) return;

        m_fields->m_gravityObjects.clear();
        for (auto* obj : CCArrayExt<GameObject*>(m_objects)) {
            if (isGravityChanger(obj)) {
                m_fields->m_gravityObjects.push_back(obj);
            }
        }

        std::sort(m_fields->m_gravityObjects.begin(), m_fields->m_gravityObjects.end(), [](GameObject* a, GameObject* b) {
            return a->getPositionX() < b->getPositionX();
        });

        if (m_levelLength > 0.0f) {
            m_fields->m_totalLevelTime = this->timeForPos({m_levelLength, 0.0f}, 0, 0, false, 0);
        }

        m_fields->m_objectsCollected = true;
    }

    std::string getObjectPercentText(GameObject* obj) {
        if (!obj || m_levelLength <= 0.0f) return "0%";

        float rawPercent = 0.0f;
        if (m_fields->m_totalLevelTime > 0.0f) {
            float objTime = this->timeForPos(obj->getPosition(), 0, 0, false, 0);
            rawPercent = (objTime / m_fields->m_totalLevelTime) * 100.0f;
        } else {
            rawPercent = (obj->getPositionX() / m_levelLength) * 100.0f;
        }

        rawPercent = std::clamp(rawPercent, 0.0f, 100.0f);

        if (GameManager::get()->getGameVariable("0126")) {
            return fmt::format("{:.2f}%", rawPercent);
        }
        return fmt::format("{}%", static_cast<int>(rawPercent));
    }

    bool init(GJGameLevel* level, bool useReplay) {
        if (!PlayLayer::init(level, useReplay)) {
            return false;
        }

        if (!Mod::get()->getSettingValue<bool>("enabled")) {
            return true;
        }

        m_fields->m_container = CCNode::create();
        m_fields->m_container->setPosition({20.0f, 18.0f});
        m_fields->m_container->setZOrder(100);
        this->addChild(m_fields->m_container);

        auto bg = CCLayerColor::create({0, 0, 0, 110}, 255.0f, 92.0f);
        bg->setPosition({0.0f, 0.0f});
        m_fields->m_container->addChild(bg, -1);

        auto nextTitle = CCLabelBMFont::create("next gravity is:", "bigFont.fnt");
        nextTitle->setScale(0.30f);
        nextTitle->setAnchorPoint({0.5f, 1.0f});
        nextTitle->setPosition({70.0f, 86.0f});
        m_fields->m_container->addChild(nextTitle);

        m_fields->m_nextObjectSprite = CCSprite::create();
        m_fields->m_nextObjectSprite->setPosition({70.0f, 48.0f});
        m_fields->m_container->addChild(m_fields->m_nextObjectSprite);

        m_fields->m_nextGravValue = CCLabelBMFont::create("none", "bigFont.fnt");
        m_fields->m_nextGravValue->setScale(0.22f);
        m_fields->m_nextGravValue->setAnchorPoint({0.5f, 1.0f});
        m_fields->m_nextGravValue->setPosition({70.0f, 20.0f});
        m_fields->m_container->addChild(m_fields->m_nextGravValue);

        auto currTitle = CCLabelBMFont::create("current gravity:", "bigFont.fnt");
        currTitle->setScale(0.30f);
        currTitle->setAnchorPoint({0.5f, 1.0f});
        currTitle->setPosition({192.0f, 86.0f});
        m_fields->m_container->addChild(currTitle);

        m_fields->m_currentGravValue = CCLabelBMFont::create("normal", "bigFont.fnt");
        m_fields->m_currentGravValue->setScale(0.32f);
        m_fields->m_currentGravValue->setAnchorPoint({0.5f, 1.0f});
        m_fields->m_currentGravValue->setPosition({192.0f, 56.0f});
        m_fields->m_container->addChild(m_fields->m_currentGravValue);

        collectGravityObjects();

        return true;
    }

    void copyObjectVisual(int objectId, float scale, ccColor3B tint = {255, 255, 255}, float rotation = 0.0f) {
        if (!m_fields->m_nextObjectSprite) return;

        auto frameName = ObjectToolbox::sharedState()->intKeyToFrame(objectId);
        auto frame = CCSpriteFrameCache::sharedSpriteFrameCache()->spriteFrameByName(frameName);

        if (frame) {
            m_fields->m_nextObjectSprite->setVisible(true);
            m_fields->m_nextObjectSprite->setDisplayFrame(frame);
            m_fields->m_nextObjectSprite->setColor(tint);
            m_fields->m_nextObjectSprite->setScale(scale);
            m_fields->m_nextObjectSprite->setRotation(rotation);
        } else {
            m_fields->m_nextObjectSprite->setVisible(false);
        }
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        if (!m_player1 || !m_fields->m_container) return;

        if (!m_fields->m_objectsCollected) {
            collectGravityObjects();
        }

        bool isUpsideDown = m_player1->m_isUpsideDown;
        m_fields->m_currentGravValue->setString(isUpsideDown ? "upside down" : "normal");

        float playerX = m_player1->getPositionX();
        GameObject* nextObj = nullptr;

        for (auto* obj : m_fields->m_gravityObjects) {
            if (obj->getPositionX() > playerX) {
                nextObj = obj;
                break;
            }
        }

        bool isHidden = isObjectHidden(nextObj);

        if (nextObj != m_fields->m_lastNextObj || isUpsideDown != m_fields->m_lastUpsideDown || isHidden != m_fields->m_lastWasHidden) {
            m_fields->m_lastNextObj = nextObj;
            m_fields->m_lastUpsideDown = isUpsideDown;
            m_fields->m_lastWasHidden = isHidden;

            if (!nextObj) {
                m_fields->m_nextGravValue->setString("none");
                if (m_fields->m_nextObjectSprite) {
                    m_fields->m_nextObjectSprite->setVisible(false);
                }
                return;
            }

            std::string percentStr = getObjectPercentText(nextObj);
            std::string hiddenSuffix = isHidden ? " (Hidden)" : "";
            auto type = nextObj->m_objectType;
            int nextId = nextObj->m_objectID;
            std::string flippedResult = isUpsideDown ? "normal" : "upside down";

            if (type == GameObjectType::NormalGravityPortal || nextId == 10) {
                m_fields->m_nextGravValue->setString(fmt::format("normal ({}){}", percentStr, hiddenSuffix).c_str());
                copyObjectVisual(10, 0.38f);
            } else if (type == GameObjectType::InverseGravityPortal || nextId == 11) {
                m_fields->m_nextGravValue->setString(fmt::format("upside down ({}){}", percentStr, hiddenSuffix).c_str());
                copyObjectVisual(11, 0.38f);
            } else if (nextId == 2926) {
                m_fields->m_nextGravValue->setString(fmt::format("{} ({}){}", flippedResult, percentStr, hiddenSuffix).c_str());
                copyObjectVisual(2926, 0.38f, {100, 255, 100});
            } else if (type == GameObjectType::GravityRing || nextId == 84) {
                m_fields->m_nextGravValue->setString(fmt::format("{} ({}){}", flippedResult, percentStr, hiddenSuffix).c_str());
                copyObjectVisual(84, 0.58f, {80, 180, 255});
            } else if (type == GameObjectType::GreenRing || nextId == 1022) {
                m_fields->m_nextGravValue->setString(fmt::format("{} ({}){}", flippedResult, percentStr, hiddenSuffix).c_str());
                copyObjectVisual(1022, 0.58f, {80, 255, 120});
            } else if (nextId == 1751) {
                float rot = nextObj->getRotation();
                m_fields->m_nextGravValue->setString(fmt::format("{} ({}){}", flippedResult, percentStr, hiddenSuffix).c_str());
                copyObjectVisual(1751, 0.58f, {255, 100, 255}, rot);
            } else if (type == GameObjectType::GravityPad || nextId == 67) {
                m_fields->m_nextGravValue->setString(fmt::format("{} ({}){}", flippedResult, percentStr, hiddenSuffix).c_str());
                copyObjectVisual(67, 0.62f, {80, 180, 255});
            } else if (nextId == 3004 || nextId == 3005 || type == GameObjectType::SpiderPad) {
                float rot = std::fmod(nextObj->getRotation(), 360.0f);
                if (rot < 0) rot += 360.0f;
                bool pointsDown = (rot > 90.0f && rot < 270.0f);

                std::string spiderResult = pointsDown ? "normal" : "upside down";
                m_fields->m_nextGravValue->setString(fmt::format("{} ({}){}", spiderResult, percentStr, hiddenSuffix).c_str());
                int visualId = (nextId == 3005 || type == GameObjectType::SpiderPad) ? 3005 : 3004;
                float scale = (visualId == 3004) ? 0.58f : 0.62f;
                copyObjectVisual(visualId, scale, {255, 120, 255}, rot);
            }
       }
    }
};
