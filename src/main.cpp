#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/LevelSelectLayer.hpp>
#include <Geode/modify/BoomScrollLayer.hpp>
#include <Geode/modify/LevelPage.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <algorithm>
#include <unordered_map>
#include <vector>

using namespace geode::prelude;

namespace {
    bool g_buildingSelect = false;      // true only while LevelSelectLayer::init runs
    bool g_returnToSelect = false;      // true if the level was started from level select
    int g_returnPage = 0;
    std::unordered_map<int, int> g_pages; // level ID -> page index

    std::vector<int> savedIDs() {
        return Mod::get()->getSavedValue<std::vector<int>>("level-ids");
    }

    bool isAdded(int id) {
        auto ids = savedIDs();
        return std::find(ids.begin(), ids.end(), id) != ids.end();
    }

    // Returns true if the level is now in the list
    bool toggleLevel(int id) {
        auto ids = savedIDs();
        auto it = std::find(ids.begin(), ids.end(), id);
        bool adding = it == ids.end();
        if (adding) ids.push_back(id);
        else ids.erase(it);
        Mod::get()->setSavedValue("level-ids", ids);
        return adding;
    }

    bool isCustomPageLevel(GJGameLevel* level) {
        return level
            && level->m_levelType != GJLevelType::Main
            && isAdded(level->m_levelID.value());
    }

    // True if the level can start without downloading anything first
    bool isReadyToPlay(GJGameLevel* level) {
        if (level->m_levelString.empty()) return false;
        // Levels with extra songs/SFX are handled by the level page
        if (!level->m_songIDs.empty() || !level->m_sfxIDs.empty()) return false;
        if (level->m_songID > 0) {
            return MusicDownloadManager::sharedState()->isSongDownloaded(level->m_songID);
        }
        return true;
    }

    char const* difficultyFrame(GJGameLevel* level) {
        if (level->m_autoLevel) return "diffIcon_auto_btn_001.png";
        if (level->m_demon.value() > 0) return "diffIcon_06_btn_001.png";
        int diff = level->m_ratings > 0 ? level->m_ratingsSum / level->m_ratings : 0;
        switch (diff) {
            case 1: return "diffIcon_01_btn_001.png";
            case 2: return "diffIcon_02_btn_001.png";
            case 3: return "diffIcon_03_btn_001.png";
            case 4: return "diffIcon_04_btn_001.png";
            case 5: return "diffIcon_05_btn_001.png";
            default: return "diffIcon_00_btn_001.png";
        }
    }
}

// Add / remove button on the online level page
class $modify(CMLLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        g_returnToSelect = false;

        // Daily, weekly and gauntlet levels are stored separately by the game
        if (level->m_dailyID.value() > 0 || level->m_gauntletLevel) return true;

        auto menu = this->getChildByID("left-side-menu");
        if (!menu) return true;

        auto sprite = CircleButtonSprite::createWithSpriteFrameName(
            "GJ_starsIcon_001.png", 1.f,
            isAdded(level->m_levelID.value()) ? CircleBaseColor::Pink : CircleBaseColor::Green,
            CircleBaseSize::Medium
        );
        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(CMLLevelInfoLayer::onToggleMain)
        );
        button->setID("toggle-main-level"_spr);
        menu->addChild(button);
        menu->updateLayout();
        return true;
    }

    void onToggleMain(CCObject*) {
        int id = m_level->m_levelID.value();

        if (!isAdded(id)) {
            bool saved = GameLevelManager::sharedState()->getSavedLevel(id) != nullptr;
            if (!saved || m_level->m_levelString.empty()) {
                FLAlertLayer::create(
                    "Not Ready", "Wait for the level to finish downloading, then try again.", "OK"
                )->show();
                return;
            }
        }

        bool added = toggleLevel(id);
        Notification::create(
            added ? "Added to Main Levels" : "Removed from Main Levels",
            NotificationIcon::Success
        )->show();
    }
};

// Insert the added levels into the level select's list
class $modify(BoomScrollLayer) {
    static BoomScrollLayer* create(
        CCArray* pages, int offset, bool looped, CCArray* objects, DynamicScrollDelegate* delegate
    ) {
        if (g_buildingSelect && objects) {
            g_buildingSelect = false;
            g_pages.clear();

            // Official levels use IDs 1-22; find where they end
            unsigned int index = 0;
            if (!Mod::get()->getSettingValue<bool>("show-first")) {
                for (unsigned int i = 0; i < objects->count(); ++i) {
                    auto level = typeinfo_cast<GJGameLevel*>(objects->objectAtIndex(i));
                    if (!level) continue;
                    int id = level->m_levelID.value();
                    if (id >= 1 && id <= 22) index = i + 1;
                }
            }

            for (int id : savedIDs()) {
                // Skips levels the player has since deleted
                auto level = GameLevelManager::sharedState()->getSavedLevel(id);
                if (!level) continue;
                objects->insertObject(level, index);
                g_pages[id] = static_cast<int>(index);
                ++index;
            }
        }
        return BoomScrollLayer::create(pages, offset, looped, objects, delegate);
    }
};

class $modify(LevelSelectLayer) {
    bool init(int page) {
        g_returnToSelect = false;
        g_buildingSelect = true;
        bool result = LevelSelectLayer::init(page);
        g_buildingSelect = false;
        return result;
    }
};

class $modify(CMLLevelPage, LevelPage) {
    void updateDynamicPage(GJGameLevel* level) {
        // Pages are reused, so undo our changes before the game redraws
        if (m_coins) {
            for (auto coin : CCArrayExt<CCSprite*>(m_coins)) coin->setVisible(true);
        }

        LevelPage::updateDynamicPage(level);

        if (!isCustomPageLevel(level)) return;

        if (m_difficultySprite) {
            if (auto frame = CCSpriteFrameCache::get()->spriteFrameByName(difficultyFrame(level))) {
                m_difficultySprite->setDisplayFrame(frame);
            }
        }
        if (m_starsLabel) {
            m_starsLabel->setString(fmt::format("{}", level->m_stars.value()).c_str());
        }
        // Secret coin icons don't apply to custom levels
        if (m_coins) {
            for (auto coin : CCArrayExt<CCSprite*>(m_coins)) coin->setVisible(false);
        }
    }

    void onPlay(CCObject* sender) {
        if (!isCustomPageLevel(m_level)) return LevelPage::onPlay(sender);
        if (m_isBusy) return;

        if (Mod::get()->getSettingValue<bool>("direct-play") && isReadyToPlay(m_level)) {
            m_isBusy = true;
            g_returnToSelect = true;
            g_returnPage = g_pages[m_level->m_levelID.value()];
            FMODAudioEngine::sharedEngine()->stopAllMusic(true);
            CCDirector::get()->replaceScene(
                CCTransitionFade::create(0.5f, PlayLayer::scene(m_level, false, false))
            );
        }
        else {
            // The level page downloads songs and other missing files
            CCDirector::get()->pushScene(
                CCTransitionFade::create(0.5f, LevelInfoLayer::scene(m_level, false))
            );
        }
    }
};

class $modify(PlayLayer) {
    void onQuit() {
        bool toSelect = g_returnToSelect;
        g_returnToSelect = false;

        PlayLayer::onQuit();

        if (toSelect) {
            CCDirector::get()->replaceScene(
                CCTransitionFade::create(0.5f, LevelSelectLayer::scene(g_returnPage))
            );
        }
    }
};
