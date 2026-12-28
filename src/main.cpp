#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/binding/LevelSettingsObject.hpp>
#include <Geode/binding/GJBaseGameLayer.hpp>
#include <Geode/binding/GameObject.hpp>

using namespace geode::prelude;

struct DecorStyle {
    const char* name;
    ccColor3B bg;
    ccColor3B ground;
    ccColor3B line;
    ccColor3B block;
    ccColor3B slope;
    ccColor3B hazard;
    ccColor3B orb;
};

static const std::vector<DecorStyle> STYLES = {
    {"Congregation",   {16, 22, 18},  {8, 12, 10},   {68, 86, 72},   {34, 46, 38},  {24, 34, 28},  {135, 155, 120}, {190, 210, 140}},
    {"Slaughterhouse", {42, 0, 0},    {18, 0, 0},    {255, 24, 24},  {14, 4, 4},    {28, 6, 6},    {255, 0, 0},     {255, 90, 90}},
    {"Deadlocked",     {0, 28, 22},   {0, 14, 12},   {0, 255, 165},  {12, 20, 18},  {18, 36, 30},  {255, 45, 75},   {0, 255, 210}},
    {"XStep",          {0, 24, 92},   {0, 12, 48},   {0, 200, 255},  {20, 55, 125}, {35, 85, 175}, {255, 230, 80},  {90, 245, 255}},
    {"Nullscapes",     {18, 18, 18},  {6, 6, 6},     {220, 220, 220},{10, 10, 10},  {24, 24, 24},  {255, 255, 255}, {175, 175, 175}},
    {"Bloodbath",      {55, 4, 4},    {24, 0, 0},    {255, 40, 20},  {32, 8, 8},    {52, 10, 10},  {255, 70, 0},    {255, 180, 40}},
    {"LIMBO",          {20, 12, 36},  {10, 6, 18},   {180, 90, 255}, {28, 18, 48},  {42, 26, 70},  {255, 75, 175},  {95, 255, 195}},
    {"Sakupen",        {58, 8, 32},   {22, 0, 12},   {255, 35, 130}, {20, 6, 14},   {38, 10, 26},  {255, 120, 190}, {80, 235, 255}},
    {"Cybernetic",     {6, 26, 48},   {4, 12, 24},   {0, 240, 255},  {14, 42, 68},  {20, 64, 98},  {255, 65, 125},  {130, 255, 110}},
};

static bool isOrbObject(GameObject* obj) {
    switch (obj->m_objectType) {
        case GameObjectType::YellowJumpRing:
        case GameObjectType::PinkJumpRing:
        case GameObjectType::RedJumpRing:
        case GameObjectType::GravityRing:
        case GameObjectType::GreenRing:
        case GameObjectType::DashRing:
        case GameObjectType::GravityDashRing:
            return true;
        default:
            return false;
    }
}

static bool isHazardObject(GameObject* obj) {
    return obj->m_objectType == GameObjectType::Hazard ||
           obj->m_objectType == GameObjectType::AnimatedHazard;
}

static bool isSlopeObject(GameObject* obj) {
    return obj->m_objectType == GameObjectType::Slope;
}

class StylePopup : public Popup<EditorUI*> {
protected:
    EditorUI* m_editorUI = nullptr;

    bool setup(EditorUI* ui) override {
        m_editorUI = ui;
        this->setTitle("Auto Decor Styles");

        auto menu = CCMenu::create();
        menu->setContentSize({300.f, 215.f});
        menu->setPosition(m_mainLayer->getContentSize() / 2.f - CCPoint{0.f, 10.f});

        auto layout = RowLayout::create()
            ->setGap(6.f)
            ->setGrowCrossAxis(true)
            ->setAxisAlignment(AxisAlignment::Center);
        menu->setLayout(layout);

        for (size_t i = 0; i < STYLES.size(); ++i) {
            auto spr = ButtonSprite::create(
                STYLES[i].name, 92, true, "bigFont.fnt", "GJ_button_01.png", 26.f, 0.55f
            );
            auto btn = CCMenuItemSpriteExtra::create(
                spr, this, menu_selector(StylePopup::onSelectStyle)
            );
            btn->setTag(static_cast<int>(i));
            menu->addChild(btn);
        }

        menu->updateLayout();
        m_mainLayer->addChild(menu);
        return true;
    }

    void onSelectStyle(CCObject* sender) {
        int idx = sender->getTag();
        if (idx < 0 || idx >= static_cast<int>(STYLES.size())) return;
        const auto& style = STYLES[idx];

        auto editor = LevelEditorLayer::get();
        if (!editor) return;

        if (auto settings = editor->m_levelSettings) {
            if (auto em = settings->m_effectManager) {
                if (auto bgAction = em->getColorAction(1000)) bgAction->m_color = style.bg;
                if (auto gAction = em->getColorAction(1001)) gAction->m_color = style.ground;
                if (auto lineAction = em->getColorAction(1002)) lineAction->m_color = style.line;
            }
        }

        if (auto objects = editor->m_objects) {
            for (auto obj : CCArrayExt<GameObject*>(objects)) {
                if (!obj) continue;
                if (isOrbObject(obj)) obj->setObjectColor(style.orb);
                else if (isHazardObject(obj)) obj->setObjectColor(style.hazard);
                else if (isSlopeObject(obj)) obj->setObjectColor(style.slope);
                else obj->setObjectColor(style.block);
            }
        }

        editor->updateBGArtOffsets(0.f);
        Notification::create(
            fmt::format("Style applied: {}", style.name),
            NotificationIcon::Success
        )->show();
        this->onClose(nullptr);
    }

public:
    static StylePopup* create(EditorUI* ui) {
        auto ret = new StylePopup();
        if (ret->initAnchored(340.f, 270.f, ui)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(DecorEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        auto menu = this->getChildByID("undo-menu");
        if (!menu) return true;

        auto spr = CircleButtonSprite::createWithSpriteFrameName(
            "GJ_paintBtn_001.png", 1.f, CircleBaseColor::Green, CircleBaseSize::Small
        );
        auto btn = CCMenuItemSpriteExtra::create(
            spr, this, menu_selector(DecorEditorUI::onOpenDecorPopup)
        );
        btn->setID("autodecor-btn"_spr);
        menu->addChild(btn);
        menu->updateLayout();

        return true;
    }

    void onOpenDecorPopup(CCObject*) {
        StylePopup::create(this)->show();
    }
};
