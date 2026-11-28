#include <Geode/Geode.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/ui/TextInput.hpp>

#include <algorithm>
#include <cmath>
#include <random>
#include <sstream>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace {
    struct DecoConfig {
        std::vector<int> objectIDs;
        int spacing = 120;
        int density = 2;
        std::string preset = "glow";
    };

    std::vector<int> parseObjectIDs(std::string const& text) {
        std::vector<int> ids;
        std::stringstream stream(text);
        std::string token;
        while (std::getline(stream, token, ',')) {
            try {
                auto first = token.find_first_not_of(" \t\r\n");
                auto last = token.find_last_not_of(" \t\r\n");
                if (first == std::string::npos) continue;
                int id = std::stoi(token.substr(first, last - first + 1));
                // Reject invalid/suspicious values; IDs must be positive.
                if (id > 0 && id < 1000000 && std::find(ids.begin(), ids.end(), id) == ids.end()) {
                    ids.push_back(id);
                }
            } catch (...) {
                // Ignore malformed tokens instead of crashing the editor.
            }
        }
        return ids;
    }

    float wave(float x, float phase, float amplitude) {
        return std::sin(x * 0.035f + phase) * amplitude;
    }

    struct Bounds {
        float minX = 300.f;
        float maxX = 1500.f;
        float minY = 90.f;
        float maxY = 240.f;
    };

    Bounds getLevelBounds(LevelEditorLayer* editor) {
        Bounds b;
        bool found = false;
        if (!editor || !editor->m_objects) return b;

        for (auto* obj : CCArrayExt<GameObject*>(editor->m_objects)) {
            if (!obj) continue;
            auto p = obj->getPosition();
            if (!found) {
                b.minX = b.maxX = p.x;
                b.minY = b.maxY = p.y;
                found = true;
            } else {
                b.minX = std::min(b.minX, p.x);
                b.maxX = std::max(b.maxX, p.x);
                b.minY = std::min(b.minY, p.y);
                b.maxY = std::max(b.maxY, p.y);
            }
        }

        // Keep a useful canvas for an almost-empty level.
        if (!found || b.maxX - b.minX < 300.f) {
            b.minX = 300.f;
            b.maxX = 1500.f;
        }
        if (!found || b.maxY - b.minY < 90.f) {
            b.minY = 90.f;
            b.maxY = 240.f;
        }
        return b;
    }

    // Creates only objects whose IDs the player explicitly supplied.
    // The user must enter decoration IDs, not gameplay block/hazard IDs.
    int generateDecoration(LevelEditorLayer* editor, DecoConfig const& cfg) {
        if (!editor || !editor->m_objects || cfg.objectIDs.empty()) return 0;

        auto bounds = getLevelBounds(editor);
        float spacing = static_cast<float>(std::clamp(cfg.spacing, 40, 400));
        int density = std::clamp(cfg.density, 1, 5);
        std::mt19937 rng(static_cast<unsigned>(std::random_device{}()));
        std::uniform_real_distribution<float> jitter(-18.f, 18.f);
        std::uniform_int_distribution<size_t> pickID(0, cfg.objectIDs.size() - 1);
        int placed = 0;
        int idCursor = 0;
        constexpr int kMaxGeneratedObjects = 600; // mobile safety cap

        auto place = [&](float x, float y) {
            if (placed >= kMaxGeneratedObjects) return;
            int id = cfg.objectIDs[static_cast<size_t>(idCursor++) % cfg.objectIDs.size()];
            auto object = editor->createObject(id, CCPoint{ x, y }, true);
            if (object) {
                editor->m_objects->addObject(object);
                ++placed;
            }
        };

        float startX = std::max(60.f, bounds.minX - 30.f);
        float endX = bounds.maxX + 90.f;
        int columns = std::clamp(static_cast<int>((endX - startX) / spacing) + 1, 2, 400);

        for (int col = 0; col < columns; ++col) {
            float x = startX + col * spacing;
            if (x > endX) break;
            float t = static_cast<float>(col);
            float topBase = bounds.maxY + 95.f;
            float bottomBase = std::max(25.f, bounds.minY - 95.f);

            if (cfg.preset == "space") {
                for (int row = 0; row < density + 1; ++row) {
                    float y = bottomBase + 35.f + row * 58.f + jitter(rng);
                    place(x + jitter(rng), y);
                }
            } else if (cfg.preset == "nature") {
                place(x, topBase + wave(t, 0.f, 28.f));
                place(x, bottomBase + wave(t, 1.8f, 24.f));
                if (density >= 3 && col % 2 == 0) place(x + 18.f, topBase + 45.f + jitter(rng));
            } else if (cfg.preset == "tech") {
                for (int row = 0; row < density; ++row) {
                    place(x, topBase + row * 42.f);
                    if (col % 2 == 0) place(x, bottomBase - row * 42.f);
                }
            } else if (cfg.preset == "fire") {
                for (int row = 0; row < density; ++row)
                    place(x + jitter(rng), bottomBase + row * 34.f + std::abs(wave(t, 0.f, 18.f)));
            } else if (cfg.preset == "dark") {
                if (col % 2 == 0) place(x, topBase + 45.f + jitter(rng));
                if (col % 3 == 0) place(x, bottomBase - 35.f + jitter(rng));
            } else if (cfg.preset == "minimal") {
                if (col % 2 == 0) place(x, topBase + 35.f);
            } else if (cfg.preset == "rainbow") {
                for (int row = 0; row < density; ++row) {
                    place(x, topBase + row * 38.f);
                    place(x, bottomBase - row * 38.f);
                }
            } else if (cfg.preset == "modern") {
                place(x, topBase + ((col % 2) ? 25.f : 55.f));
                if (density >= 3) place(x, bottomBase - ((col % 2) ? 25.f : 55.f));
            } else { // glow / random fallback
                place(x, topBase + wave(t, 0.6f, 20.f) + jitter(rng));
                place(x, bottomBase + wave(t, 2.2f, 20.f) + jitter(rng));
                if (density >= 3 && col % 2 == 0) place(x, topBase + 55.f + jitter(rng));
                if (density >= 4 && col % 3 == 0) place(x, bottomBase - 55.f + jitter(rng));
            }
        }

        // Add a small number of extra accent pieces for the random preset.
        if (cfg.preset == "random") {
            for (int i = 0; i < columns * density / 2 && placed < kMaxGeneratedObjects; ++i) {
                float x = std::uniform_real_distribution<float>(startX, endX)(rng);
                float y = std::uniform_real_distribution<float>(bounds.minY - 65.f, bounds.maxY + 65.f)(rng);
                int id = cfg.objectIDs[pickID(rng)];
                auto object = editor->createObject(id, CCPoint{ x, y }, true);
                if (object) {
                    editor->m_objects->addObject(object);
                    ++placed;
                }
            }
        }

        editor->updateOptions();
        return placed;
    }

    std::string getPreset() {
        auto value = Mod::get()->getSettingValue<std::string>("preset");
        static std::vector<std::string> allowed = {
            "glow", "modern", "fire", "space", "nature", "tech", "rainbow", "dark", "minimal", "random"
        };
        return std::find(allowed.begin(), allowed.end(), value) != allowed.end() ? value : "glow";
    }
}

class AutoDecoPopup : public FLAlertLayer {
protected:
    LevelEditorLayer* m_editor = nullptr;
    TextInput* m_idsInput = nullptr;

    bool init(LevelEditorLayer* editor) {
        if (!FLAlertLayer::init(90.f)) return false;
        m_editor = editor;

        auto win = CCDirector::sharedDirector()->getWinSize();
        auto panel = CCLayer::create();
        this->addChild(panel);

        auto bg = CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({ 360.f, 230.f });
        bg->setPosition(win / 2.f);
        panel->addChild(bg);

        auto title = CCLabelBMFont::create("AUTO DECO", "goldFont.fnt");
        title->setPosition({ win.width / 2.f, win.height / 2.f + 88.f });
        title->setScale(0.8f);
        panel->addChild(title);

        auto preset = getPreset();
        auto presetLabel = CCLabelBMFont::create(("Preset: " + preset).c_str(), "chatFont.fnt");
        presetLabel->setPosition({ win.width / 2.f, win.height / 2.f + 55.f });
        presetLabel->setScale(0.7f);
        panel->addChild(presetLabel);

        auto hint = CCLabelBMFont::create("Enter verified decoration object IDs, separated by commas", "chatFont.fnt");
        hint->setPosition({ win.width / 2.f, win.height / 2.f + 27.f });
        hint->setScale(0.48f);
        panel->addChild(hint);

        m_idsInput = TextInput::create(310.f, "Example: 1,2,3", "chatFont.fnt");
        m_idsInput->setPosition({ win.width / 2.f, win.height / 2.f - 8.f });
        m_idsInput->setFilter("0123456789,");
        m_idsInput->setString(Mod::get()->getSettingValue<std::string>("object-ids"));
        panel->addChild(m_idsInput);

        auto menu = CCMenu::create();
        menu->setPosition(win / 2.f);
        panel->addChild(menu);

        auto applySprite = ButtonSprite::create("Generate Deco", "goldFont.fnt", "GJ_button_01.png");
        applySprite->setScale(0.8f);
        auto apply = CCMenuItemSpriteExtra::create(applySprite, this, menu_selector(AutoDecoPopup::onGenerate));
        apply->setPosition({ 0.f, -72.f });
        menu->addChild(apply);

        auto closeSprite = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
        auto close = CCMenuItemSpriteExtra::create(closeSprite, this, menu_selector(AutoDecoPopup::onClose));
        close->setPosition({ -165.f, 100.f });
        menu->addChild(close);

        this->setKeypadEnabled(true);
        this->setTouchEnabled(true);
        return true;
    }

    void onGenerate(CCObject*) {
        auto idsText = m_idsInput ? m_idsInput->getString() : "";
        auto ids = parseObjectIDs(idsText);
        if (ids.empty()) {
            FLAlertLayer::create("Auto Deco", "No valid object IDs. Enter one or more verified decoration IDs separated by commas.", "OK")->show();
            return;
        }

        Mod::get()->setSettingValue<std::string>("object-ids", idsText);
        DecoConfig cfg;
        cfg.objectIDs = std::move(ids);
        cfg.preset = getPreset();
        cfg.spacing = Mod::get()->getSettingValue<int64_t>("spacing");
        cfg.density = Mod::get()->getSettingValue<int64_t>("density");

        int count = generateDecoration(m_editor, cfg);
        auto message = "Auto Deco finished. Added " + std::to_string(count) + " objects. Use Undo (Ctrl+Z) if the result is not what you wanted.";
        FLAlertLayer::create("Auto Deco", message.c_str(), "OK")->show();
        this->onClose(nullptr);
    }

    void onClose(CCObject*) {
        this->setKeyboardEnabled(false);
        this->removeFromParentAndCleanup(true);
    }

    void keyBackClicked() override { onClose(nullptr); }

public:
    static AutoDecoPopup* create(LevelEditorLayer* editor) {
        auto ret = new AutoDecoPopup();
        if (ret && ret->init(editor)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class $modify(AutoDecoEditorPauseLayer, EditorPauseLayer) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorPauseLayer::init(editorLayer)) return false;

        auto menu = this->getChildByType<CCMenu>(0);
        if (menu) {
            auto sprite = ButtonSprite::create("Auto Deco", "goldFont.fnt", "GJ_button_04.png");
            sprite->setScale(0.75f);
            auto button = CCMenuItemSpriteExtra::create(
                sprite, this, menu_selector(AutoDecoEditorPauseLayer::onAutoDeco)
            );
            button->setID("autodeco-open-button");
            menu->addChild(button);
            menu->updateLayout();
        }
        return true;
    }

    void onAutoDeco(CCObject*) {
        AutoDecoPopup::create(m_editorLayer)->show();
    }
};
