#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

#include "BlockLibrary.hpp"
#include "DecoPopup.hpp"
#include "Presets.hpp"

using namespace geode::prelude;

$execute {
    auto problem = adm::validateLibrary();
    if (problem.empty()) {
        size_t total = 0;
        for (int i = 0; i < adm::kStyleCount; ++i) {
            total += adm::designsFor(static_cast<adm::StyleId>(i)).size();
        }
        log::info("Auto Decoration Mod: loaded {} styles, {} block designs", adm::kStyleCount, total);
    } else {
        log::error("Auto Decoration Mod: block library problem: {}", problem);
    }
}

class $modify(AutoDecoEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editor) {
        if (!EditorUI::init(editor)) {
            return false;
        }

        auto* sprite = ButtonSprite::create("Deco", 40, true, "bigFont.fnt", "GJ_button_04.png", 30.f, 0.6f);
        auto* button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(AutoDecoEditorUI::onAutoDeco)
        );
        button->setID("auto-deco-button"_spr);

        CCMenu* host = nullptr;
        for (auto const* id : {"undo-menu", "settings-menu", "editor-buttons-menu"}) {
            if (auto* menu = typeinfo_cast<CCMenu*>(this->getChildByID(id))) {
                host = menu;
                break;
            }
        }

        if (host) {
            host->addChild(button);
            host->updateLayout();
        }
        else {
            auto winSize = CCDirector::sharedDirector()->getWinSize();
            auto* menu = CCMenu::create();
            menu->setID("auto-deco-menu"_spr);
            menu->setPosition({0.f, 0.f});
            button->setPosition({winSize.width - 40.f, winSize.height - 110.f});
            menu->addChild(button);
            this->addChild(menu, 100);
        }

        return true;
    }

    void onAutoDeco(CCObject*) {
        adm::DecoPopup::create()->show();
    }
};
