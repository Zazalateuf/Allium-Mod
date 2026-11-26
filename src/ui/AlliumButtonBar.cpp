#include <ui/AlliumButtonBar.hpp>
#include <manager/BrushManager.hpp>
#include <util/BrushDrawer.hpp>
#include <util/CurveBrushDrawer.hpp>
#include <util/FreeBrushDrawer.hpp>
#include <util/LineBrushDrawer.hpp>
#include <util/PolygonBrushDrawer.hpp>
#include <util/TextBrushDrawer.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <ui/SupportPopup.hpp>
#include <alphalaneous.editortab_api/API.hpp>

using namespace allium;
using namespace geode::prelude;

AlliumButtonBar* AlliumButtonBar::create(EditorUI* editorUI) {
    auto ret = new (std::nothrow) AlliumButtonBar();
    if (ret && ret->init(editorUI)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool AlliumButtonBar::init(EditorUI* editorUI) {
    if (!CCNode::init()) return false;

    auto giftButton = this->addButton(
        "GiftIcon.png"_spr, "GiftButton.png"_spr, "gift-button"_spr,
        [](auto sender) {
            SupportPopup::create()->show();
        }
    );
    if (!Mod::get()->getSavedValue<bool>("allium-gift-popup-shown", false)) {
        auto giftGlow = CCSprite::create("ButtonGlow.png"_spr);
        giftGlow->setColor(ccc3(255, 255, 0));
        giftGlow->setScale(0.95f);
        giftGlow->setZOrder(-1);
        giftGlow->setOpacity(150);
        giftGlow->setBlendFunc({GL_ONE, GL_ONE});
        giftGlow->runAction(CCRepeatForever::create(
            CCSequence::create(CCFadeTo::create(1.5f, 50), CCFadeTo::create(1.5f, 150), nullptr)
        ));
        giftButton->addChildAtPosition(giftGlow, Anchor::Center, ccp(0, 0));
    }
    
    auto panToggle = this->addDefaultToggle(
        "PanIcon.png"_spr, "pan-toggle"_spr, 
        [](auto sender) {
            BrushManager::get()->m_panEditorInBrush = !BrushManager::get()->m_panEditorInBrush;
        }
    );
    BrushManager::get()->m_panEditorInBrush = false;


    m_lineToggle = this->addDefaultToggle(
        "LineIcon.png"_spr, "line-toggle"_spr,
        [=, this](auto sender) {
            this->resetToggles(sender);
            if (sender->isToggled()) return;
            m_brushDrawer = LineBrushDrawer::create();
            LevelEditorLayer::get()->m_objectLayer->addChild(m_brushDrawer);
            m_brushDrawer->setID("brush-drawer"_spr);
        }
    );

    m_curveToggle = this->addDefaultToggle(
        "BezierIcon.png"_spr, "curve-toggle"_spr,
        [=, this](auto sender) {
            this->resetToggles(sender);
            if (sender->isToggled()) return;
            m_brushDrawer = CurveBrushDrawer::create();
            LevelEditorLayer::get()->m_objectLayer->addChild(m_brushDrawer);
            m_brushDrawer->setID("brush-drawer"_spr);
        }
    );

    m_freeToggle = this->addDefaultToggle(
        "BrushIcon.png"_spr, "free-toggle"_spr,
        [=, this](auto sender) {
            this->resetToggles(sender);
            if (sender->isToggled()) return;
            m_brushDrawer = FreeBrushDrawer::create();
            LevelEditorLayer::get()->m_objectLayer->addChild(m_brushDrawer);
            m_brushDrawer->setID("brush-drawer"_spr);
        }
    );

    m_polygonToggle = this->addDefaultToggle(
        "PolygonIcon.png"_spr, "polygon-toggle"_spr,
        [=, this](auto sender) {
            this->resetToggles(sender);
            if (sender->isToggled()) return;
            m_brushDrawer = PolygonBrushDrawer::create();
            LevelEditorLayer::get()->m_objectLayer->addChild(m_brushDrawer);
            m_brushDrawer->setID("brush-drawer"_spr);
        }
    );

    m_textToggle = this->addDefaultToggle(
        "TextIcon.png"_spr, "text-toggle"_spr,
        [=, this](auto sender) {
            this->resetToggles(sender);
            if (sender->isToggled()) return;
            m_brushDrawer = TextBrushDrawer::create();
            LevelEditorLayer::get()->m_objectLayer->addChild(m_brushDrawer);
            m_brushDrawer->setID("brush-drawer"_spr);
        }
    );

    // auto colorButton = this->addDefaultButton(
    //     "PaletteIcon.png"_spr, "color-button"_spr,
    //     [](auto sender) {
    //         geode::openSettingsPopup(Mod::get());
    //     }
    // );

    auto settingButton = this->addDefaultButton(
        "SettingIcon.png"_spr, "setting-button"_spr,
        [](auto sender) {
            geode::openSettingsPopup(Mod::get());
        }
    );

    auto finalizeButton = this->addDefaultButton(
        "FinalizeIcon.png"_spr, "finalize-button"_spr,
        [this](auto sender) {
            if (m_brushDrawer) {
                m_brushDrawer->clearOverlay();
                m_brushDrawer->updateLine();
            }
        }
    );

    // EditorTab API v3: le contenu de l'onglet est un EditorTab construit directement avec la liste des boutons.
    // IMPORTANT : EditorTab::create() sans argument crée un onglet "itemless" qui IGNORE les items ajoutés
    // avec addItem() (onglet vide). Il faut donc passer les boutons à create().
    auto tabNode = alpha::editor_tabs::EditorTab::create(
        std::span<geode::Ref<cocos2d::CCNode>>{m_buttons}
    );
    if (!tabNode) return false;
    tabNode->setID("allium-tab-bar"_spr);
    m_tabNode = tabNode;

    return true;
}

void AlliumButtonBar::resetToggles(CCObject* sender) {
    if (sender != m_lineToggle) m_lineToggle->toggle(false);
    if (sender != m_curveToggle) m_curveToggle->toggle(false);
    if (sender != m_freeToggle) m_freeToggle->toggle(false);
    if (sender != m_polygonToggle) m_polygonToggle->toggle(false);
    if (sender != m_textToggle) m_textToggle->toggle(false);
    if (m_brushDrawer) {
        m_brushDrawer->clearOverlay();
        m_brushDrawer->updateLine();
        m_brushDrawer->removeFromParent();
        m_brushDrawer = nullptr;
    }
    EditorUI::get()->deselectAll();
}

CCNode* AlliumButtonBar::getTabNode() const {
    return m_tabNode;
}

BrushDrawer* AlliumButtonBar::getBrushDrawer() const {
    return m_brushDrawer;
}

CCMenuItemSpriteExtra* AlliumButtonBar::addDefaultButton(
    std::string_view spriteName, std::string_view id, 
    std::function<void(CCMenuItemSpriteExtra*)> const& callback
) {
    return this->addButton(spriteName, "NeutralButton.png"_spr, id, callback);
}

CCMenuItemSpriteExtra* AlliumButtonBar::addButton(
    std::string_view spriteName, std::string_view bgName, std::string_view id, 
    std::function<void(CCMenuItemSpriteExtra*)> const& callback
) {
    auto sprite = CCSprite::createWithSpriteFrameName(spriteName.data());
    auto bg = CCSprite::create(bgName.data());
    bg->addChildAtPosition(sprite, Anchor::Center, ccp(0, 0));

    auto button = CCMenuItemExt::createSpriteExtra(
        bg,
        [=](CCObject* sender) {
            callback(static_cast<CCMenuItemSpriteExtra*>(sender));
        }
    );
    button->setID(id.data());
    m_buttons.push_back(button);
    return button;
}

MenuItemTogglerExtra* AlliumButtonBar::addDefaultToggle(
    std::string_view spriteName, std::string_view id,
    std::function<void(MenuItemTogglerExtra*)> const& callback
) {
    return this->addToggle(spriteName, "DeactiveButton.png"_spr, "ActiveButton.png"_spr, id, callback);
}

MenuItemTogglerExtra* AlliumButtonBar::addToggle(
    std::string_view spriteName, std::string_view bgOnName, std::string_view bgOffName, std::string_view id, 
    std::function<void(MenuItemTogglerExtra*)> const& callback
) {
    auto sprite = CCSprite::createWithSpriteFrameName(spriteName.data());
    auto bgOff = CCSprite::create(bgOffName.data());
    bgOff->addChildAtPosition(sprite, Anchor::Center, ccp(0, 0));

    sprite = CCSprite::createWithSpriteFrameName(spriteName.data());
    auto bgOn = CCSprite::create(bgOnName.data());
    bgOn->addChildAtPosition(sprite, Anchor::Center, ccp(0, 0));

    auto button = MenuItemTogglerExtra::create(
        bgOn,
        bgOff,
        callback
    );
    button->setID(id.data());
    m_buttons.push_back(button);
    return button;
}
