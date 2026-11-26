#include <Geode/Geode.hpp>
#include <manager/BrushManager.hpp>
#include <ui/AlliumButtonBar.hpp>
#include <util/BrushDrawer.hpp>
#include <alphalaneous.editortab_api/API.hpp>

using namespace geode::prelude;
using namespace allium;

$on_mod(Loaded) {
    listenForKeybindSettingPresses("pan-editor-in-brush", [](Keybind const& keybind, bool down, bool repeat, double timestamp) {
        BrushManager::get()->m_tempPanEditorInBrush = down;
    }, Mod::get());
}

#include <Geode/modify/EditorUI.hpp>

struct EditorUIHook : Modify<EditorUIHook, EditorUI> {
    struct Fields {
        geode::Ref<AlliumButtonBar> m_buttonBar;
        bool m_deselected = false;
        bool m_outsideDeadzone = false;
    };

    $override
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        if (!Mod::get()->getSavedValue<bool>("allium-build-tab-announcement-shown", false)) {
            auto popup = FLAlertLayer::create(
                "Allium", "Allium is available in the build tab now! You can access it there.", "OK"
            );
            popup->m_scene = m_editorLayer;
            popup->show();

            Mod::get()->setSavedValue("allium-build-tab-announcement-shown", true);
        }

        // EditorTab API v3 (GD 2.2091): tabs are created from a mode, with a tab node and an icon node
        m_fields->m_buttonBar = AlliumButtonBar::create(this);
        if (!m_fields->m_buttonBar) return true;

        // getTabNode() renvoie un CCNode*, mais createTab() attend un EditorTab*
        // (le noeud a bien été créé via EditorTab::create() dans AlliumButtonBar::init)
        auto tabNode = static_cast<alpha::editor_tabs::EditorTab*>(m_fields->m_buttonBar->getTabNode());
        if (!tabNode) return true;

        auto icon = CCSprite::createWithSpriteFrameName("EditorIcon.png"_spr);
        icon->setScale(0.2f);

        auto buildMode = alpha::editor_tabs::getMode(alpha::editor_tabs::Build);
        auto tab = buildMode->createTab("allium"_spr, tabNode, icon);

        // do something when the tab is entered and exited
        tabNode->addEventListener(
            alpha::editor_tabs::Tab::SwitchTabEvent(tab),
            [this](bool show) {
                if (!m_fields->m_buttonBar) return;
                if (!show) {
                    if (!m_fields->m_deselected) m_fields->m_buttonBar->resetToggles(nullptr);
                    m_fields->m_deselected = true;
                }
                else {
                    m_fields->m_deselected = false;
                }
            }
        );

        return true;
    }

    bool hasActiveBrush() {
        return !BrushManager::get()->panEditorInBrush()
            && m_fields->m_buttonBar
            && m_fields->m_buttonBar->getBrushDrawer();
    }

    CCPoint getLayerPosition(CCTouch* touch) {
        auto objectLayer = LevelEditorLayer::get()->m_objectLayer;
        auto glPoint = CCDirector::get()->convertToGL(
            m_fields->m_outsideDeadzone ? touch->getLocationInView() : touch->getStartLocationInView()
        );
        return objectLayer->convertToNodeSpace(this->convertToWorldSpace(glPoint));
    }

    $override
    bool ccTouchBegan(CCTouch* touch, CCEvent* event) {
        if (this->hasActiveBrush()) {
            auto layerPosition = this->getLayerPosition(touch);
            m_fields->m_outsideDeadzone = !m_fields->m_buttonBar->getBrushDrawer()->usesDeadzone();
            m_fields->m_buttonBar->getBrushDrawer()->handleTouchStart(layerPosition);

            return true;
        }
        return EditorUI::ccTouchBegan(touch, event);
    }

    $override
    void ccTouchMoved(CCTouch* touch, CCEvent* event) {
        if (this->hasActiveBrush()) {
            if (!m_fields->m_outsideDeadzone) {
                auto deadzone = Mod::get()->getSettingValue<double>("deadzone-radius");
                m_fields->m_outsideDeadzone = ccpDistance(touch->getStartLocation(), touch->getLocation()) > deadzone;
            }
            if (m_fields->m_outsideDeadzone) {
                auto layerPosition = this->getLayerPosition(touch);
                m_fields->m_buttonBar->getBrushDrawer()->handleTouchMove(layerPosition);
            }

            return;
        }
        return EditorUI::ccTouchMoved(touch, event);
    }

    $override
    void ccTouchEnded(CCTouch* touch, CCEvent* event) {
        if (this->hasActiveBrush()) {
            auto layerPosition = this->getLayerPosition(touch);
            m_fields->m_buttonBar->getBrushDrawer()->handleTouchEnd(layerPosition);

            return;
        }
        return EditorUI::ccTouchEnded(touch, event);
    }

    $override
    void updateZoom(float zoom) {
        EditorUI::updateZoom(zoom);
        if (!m_fields->m_buttonBar) return;
        if (auto drawer = m_fields->m_buttonBar->getBrushDrawer()) {
            if (drawer->isOverlayVisible()) {
                drawer->updateOverlay();
            }
        }
    }
};
