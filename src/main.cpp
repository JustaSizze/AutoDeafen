#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <windows.h>

using namespace geode::prelude;

bool g_isDeafened = false;

void showCustomToast(const std::string& text) {
    if (!Mod::get()->getSettingValue<bool>("show-toast")) return;

    int opacityPct = Mod::get()->getSettingValue<int64_t>("notif-opacity");
    if (opacityPct <= 0) return;

    GLubyte targetAlpha = static_cast<GLubyte>((opacityPct * 255) / 100);
    auto scene = CCDirector::sharedDirector()->getRunningScene();
    if (!scene) return;

    if (auto old = scene->getChildByTag(948271)) {
        old->removeFromParent();
    }

    auto winSize = CCDirector::sharedDirector()->getWinSize();
    auto container = CCNode::create();
    container->setTag(948271);
    container->setPosition({ winSize.width / 2.f, 18.f });
    container->setZOrder(9999);

    float boxW = 210.f;
    float boxH = 24.f;
    auto bg = CCLayerColor::create({ 15, 18, 30, 0 }, boxW, boxH);
    bg->setPosition({ -boxW / 2.f, -boxH / 2.f });
    container->addChild(bg);

    auto label = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
    label->setScale(0.38f);
    label->setOpacity(0);
    container->addChild(label);

    scene->addChild(container);

    bg->runAction(CCSequence::create(
        CCFadeTo::create(0.18f, targetAlpha),
        CCDelayTime::create(0.85f),
        CCFadeTo::create(0.25f, 0),
        nullptr
    ));

    label->runAction(CCSequence::create(
        CCFadeTo::create(0.18f, targetAlpha),
        CCDelayTime::create(0.85f),
        CCFadeTo::create(0.25f, 0),
        nullptr
    ));

    container->runAction(CCSequence::create(
        CCDelayTime::create(1.30f),
        CCRemoveSelf::create(),
        nullptr
    ));
}

void sendF9Key() {
    INPUT inputs[2] = {};
    inputs[0].type = INPUT_KEYBOARD;
    inputs[0].ki.wVk = VK_F9;
    inputs[0].ki.wScan = MapVirtualKey(VK_F9, MAPVK_VK_TO_VSC);

    inputs[1].type = INPUT_KEYBOARD;
    inputs[1].ki.wVk = VK_F9;
    inputs[1].ki.wScan = MapVirtualKey(VK_F9, MAPVK_VK_TO_VSC);
    inputs[1].ki.dwFlags = KEYEVENTF_KEYUP;

    SendInput(2, inputs, sizeof(INPUT));
}

void setDiscordDeafen(bool deafen) {
    if (g_isDeafened == deafen) return;
    g_isDeafened = deafen;

    sendF9Key();
    showCustomToast(g_isDeafened ? "Discord: Deafened" : "Discord: Undeafened");
}

class AutoDeafenPopup : public geode::Popup {
protected:
    CCLabelBMFont* m_percentLabel = nullptr;
    CCLabelBMFont* m_opacityLabel = nullptr;
    Slider* m_percentSlider = nullptr;
    Slider* m_opacitySlider = nullptr;

    bool init() {
        if (!Popup::init(310.f, 245.f)) return false;

        this->setTitle("AutoDeafen Settings");

        auto winSize = m_mainLayer->getContentSize();

        bool isEnabled = Mod::get()->getSettingValue<bool>("enabled");
        auto enabledToggle = CCMenuItemToggler::createWithStandardSprites(
            this,
            menu_selector(AutoDeafenPopup::onToggleEnabled),
            0.7f
        );
        enabledToggle->toggle(isEnabled);
        enabledToggle->setPosition({ winSize.width / 2.f - 110.f, winSize.height - 52.f });
        m_buttonMenu->addChild(enabledToggle);

        auto enabledLabel = CCLabelBMFont::create("Enabled", "bigFont.fnt");
        enabledLabel->setScale(0.48f);
        enabledLabel->setAnchorPoint({ 0.f, 0.5f });
        enabledLabel->setPosition({ winSize.width / 2.f - 93.f, winSize.height - 52.f });
        m_mainLayer->addChild(enabledLabel);

        bool showToast = Mod::get()->getSettingValue<bool>("show-toast");
        auto toastToggle = CCMenuItemToggler::createWithStandardSprites(
            this,
            menu_selector(AutoDeafenPopup::onToggleToast),
            0.7f
        );
        toastToggle->toggle(showToast);
        toastToggle->setPosition({ winSize.width / 2.f + 15.f, winSize.height - 52.f });
        m_buttonMenu->addChild(toastToggle);

        auto toastLabel = CCLabelBMFont::create("Show Toast", "bigFont.fnt");
        toastLabel->setScale(0.48f);
        toastLabel->setAnchorPoint({ 0.f, 0.5f });
        toastLabel->setPosition({ winSize.width / 2.f + 32.f, winSize.height - 52.f });
        m_mainLayer->addChild(toastLabel);

        int curPct = Mod::get()->getSettingValue<int64_t>("trigger-percent");
        m_percentLabel = CCLabelBMFont::create(
            fmt::format("Trigger Percent: {}%", curPct).c_str(),
            "goldFont.fnt"
        );
        m_percentLabel->setScale(0.55f);
        m_percentLabel->setPosition({ winSize.width / 2.f, winSize.height - 88.f });
        m_mainLayer->addChild(m_percentLabel);

        m_percentSlider = Slider::create(this, menu_selector(AutoDeafenPopup::onPercentChanged), 0.75f);
        m_percentSlider->setPosition({ winSize.width / 2.f, winSize.height - 114.f });
        m_percentSlider->setValue((curPct - 1) / 98.f);
        m_mainLayer->addChild(m_percentSlider);

        int curOp = Mod::get()->getSettingValue<int64_t>("notif-opacity");
        m_opacityLabel = CCLabelBMFont::create(
            fmt::format("Toast Opacity: {}%", curOp).c_str(),
            "goldFont.fnt"
        );
        m_opacityLabel->setScale(0.55f);
        m_opacityLabel->setPosition({ winSize.width / 2.f, winSize.height - 148.f });
        m_mainLayer->addChild(m_opacityLabel);

        m_opacitySlider = Slider::create(this, menu_selector(AutoDeafenPopup::onOpacityChanged), 0.75f);
        m_opacitySlider->setPosition({ winSize.width / 2.f, winSize.height - 174.f });
        m_opacitySlider->setValue(curOp / 100.f);
        m_mainLayer->addChild(m_opacitySlider);

        auto testBtnSpr = ButtonSprite::create("Test F9 & Toast", "goldFont.fnt", "GJ_button_01.png", 0.7f);
        auto testBtn = CCMenuItemSpriteExtra::create(
            testBtnSpr,
            this,
            menu_selector(AutoDeafenPopup::onTestButton)
        );
        testBtn->setPosition({ winSize.width / 2.f, 32.f });
        m_buttonMenu->addChild(testBtn);

        return true;
    }

    void onToggleEnabled(CCObject* sender) {
        bool cur = Mod::get()->getSettingValue<bool>("enabled");
        bool newState = !cur;
        Mod::get()->setSettingValue<bool>("enabled", newState);
        if (!newState && g_isDeafened) {
            setDiscordDeafen(false);
        }
    }

    void onToggleToast(CCObject* sender) {
        bool cur = Mod::get()->getSettingValue<bool>("show-toast");
        Mod::get()->setSettingValue<bool>("show-toast", !cur);
    }

    void onPercentChanged(CCObject* sender) {
        float val = m_percentSlider->getThumb()->getValue();
        int pct = static_cast<int>(std::round(1 + val * 98));
        Mod::get()->setSettingValue<int64_t>("trigger-percent", pct);
        m_percentLabel->setString(fmt::format("Trigger Percent: {}%", pct).c_str());
    }

    void onOpacityChanged(CCObject* sender) {
        float val = m_opacitySlider->getThumb()->getValue();
        int op = static_cast<int>(std::round(val * 100));
        Mod::get()->setSettingValue<int64_t>("notif-opacity", op);
        m_opacityLabel->setString(fmt::format("Toast Opacity: {}%", op).c_str());
    }

    void onTestButton(CCObject* sender) {
        sendF9Key();
        showCustomToast("Discord: Test Toggle (F9)");
    }

public:
    static AutoDeafenPopup* create() {
        auto ret = new AutoDeafenPopup();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class $modify(AutoDeafenMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto menu = CCMenu::create();
        menu->setPosition({ 0.f, 0.f });
        this->addChild(menu);

        auto btnSpr = CircleButtonSprite::createWithSpriteFrameName(
            "GJ_optionsBtn_001.png",
            0.85f,
            CircleBaseColor::DarkPurple,
            CircleBaseSize::Small
        );
        auto btn = CCMenuItemSpriteExtra::create(
            btnSpr,
            this,
            menu_selector(AutoDeafenMenuLayer::onOpenSettings)
        );

        float leftEdge = CCDirector::sharedDirector()->getScreenLeft();
        float posY = 168.f;
        if (auto nameLabel = this->getChildByID("player-username")) {
            posY = nameLabel->getPositionY() + 26.f;
        }
        btn->setPosition({ leftEdge + 22.f, posY });

        menu->addChild(btn);
        return true;
    }

    void onOpenSettings(CCObject*) {
        AutoDeafenPopup::create()->show();
    }
};

class $modify(AutoDeafenPlayLayer, PlayLayer) {
    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

if (!Mod::get()->getSettingValue<bool>("enabled")) return;
if (m_isPracticeMode || m_isTestMode) return;
int targetPercent = Mod::get()->getSettingValue<int64_t>("trigger-percent");
float currentPercent = this->getCurrentPercent();
if (!g_isDeafened && currentPercent >= targetPercent && m_player1 && !m_player1->m_isDead) {
setDiscordDeafen(true);
}
}
void destroyPlayer(PlayerObject* player, GameObject* object) {
PlayLayer::destroyPlayer(player, object);
if (g_isDeafened && m_player1 && m_player1->m_isDead) {
setDiscordDeafen(false);
}
}
void resetLevel() {
PlayLayer::resetLevel();
setDiscordDeafen(false);
}
void levelComplete() {
PlayLayer::levelComplete();
setDiscordDeafen(false);
}
void onQuit() {
setDiscordDeafen(false);
PlayLayer::onQuit();
}
};