#include "TestFramework.h"

#include "ui/core/UIAnchor.h"
#include "ui/core/UICanvas.h"
#include "ui/core/UINode.h"
#include "ui/layout/UIGridPanel.h"
#include "ui/layout/UIStackPanel.h"
#include "ui/style/UITheme.h"
#include "ui/widgets/UIButton.h"
#include "ui/widgets/UIInputField.h"
#include "ui/widgets/UIProgressBar.h"

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_keycode.h>

using namespace lacrima::ui;

DT_TEST(UIAnchor_ComputeRect_PointAndStretch)
{
    const UIRect parent{ 100.0f, 50.0f, 800.0f, 600.0f };

    UILayoutParams centered{};
    centered.anchor = UIAnchor::Center();
    centered.width  = UISizeValue::Pixels(200.0f);
    centered.height = UISizeValue::Pixels(100.0f);
    const UIRect r1 = ComputeRect(centered, parent);
    DT_EXPECT_NEAR(r1.x, 400.0f, 0.01f);
    DT_EXPECT_NEAR(r1.y, 300.0f, 0.01f);
    DT_EXPECT_NEAR(r1.width, 200.0f, 0.01f);
    DT_EXPECT_NEAR(r1.height, 100.0f, 0.01f);

    UILayoutParams stretched{};
    stretched.anchor = UIAnchor::StretchAll();
    stretched.offset = UIMargin(10.0f, 20.0f, 10.0f, 20.0f);
    const UIRect r2 = ComputeRect(stretched, parent);
    DT_EXPECT_NEAR(r2.x, 110.0f, 0.01f);
    DT_EXPECT_NEAR(r2.y, 70.0f, 0.01f);
    DT_EXPECT_NEAR(r2.width, 780.0f, 0.01f);
    DT_EXPECT_NEAR(r2.height, 560.0f, 0.01f);
}

DT_TEST(UIStackAndGridLayout_PositionsChildren)
{
    auto stack = std::make_unique<UIStackPanel>("Stack", UIOrientation::Vertical, 10.0f);
    stack->Layout().anchor = UIAnchor::TopLeft();
    stack->Layout().width  = UISizeValue::Pixels(300.0f);
    stack->Layout().height = UISizeValue::Pixels(400.0f);

    auto b1 = std::make_unique<UIButton>("Btn1", "One");
    b1->Layout().width  = UISizeValue::Pixels(120.0f);
    b1->Layout().height = UISizeValue::Pixels(40.0f);
    auto* b1Ptr = stack->AddChild(std::move(b1));

    auto b2 = std::make_unique<UIButton>("Btn2", "Two");
    b2->Layout().width  = UISizeValue::Pixels(120.0f);
    b2->Layout().height = UISizeValue::Pixels(40.0f);
    auto* b2Ptr = stack->AddChild(std::move(b2));

    stack->ComputeLayout({ 0.0f, 0.0f, 1280.0f, 720.0f });
    DT_EXPECT_NEAR(b1Ptr->GetComputedRect().y, 0.0f, 0.01f);
    DT_EXPECT_NEAR(b2Ptr->GetComputedRect().y, 50.0f, 0.01f);

    auto grid = std::make_unique<UIGridPanel>("Grid", 2, 64.0f, 64.0f, 8.0f);
    grid->Layout().width  = UISizeValue::Auto();
    grid->Layout().height = UISizeValue::Auto();
    for (int i = 0; i < 3; ++i)
    {
        grid->AddChild(std::make_unique<UINode>("Slot"));
    }
    grid->ComputeLayout({ 0.0f, 0.0f, 1280.0f, 720.0f });
    DT_EXPECT_NEAR(grid->GetComputedRect().width, 136.0f, 0.01f);
    DT_EXPECT_NEAR(grid->GetComputedRect().height, 136.0f, 0.01f);
    DT_EXPECT_NEAR(grid->GetChild(2)->GetComputedRect().x, 0.0f, 0.01f);
    DT_EXPECT_NEAR(grid->GetChild(2)->GetComputedRect().y, 72.0f, 0.01f);
}

DT_TEST(UICanvas_InputRoutingAndWidgets)
{
    UICanvas canvas;
    canvas.SetViewportSize(1280, 720, 1.0f);

    bool clicked = false;
    auto btn = std::make_unique<UIButton>("PlayBtn", "Play");
    btn->Layout().anchor = UIAnchor::TopLeft();
    btn->Layout().offset = UIMargin(20.0f, 20.0f, 0.0f, 0.0f);
    btn->Layout().width  = UISizeValue::Pixels(100.0f);
    btn->Layout().height = UISizeValue::Pixels(40.0f);
    btn->SetOnClick([&]() { clicked = true; });
    auto* btnPtr = static_cast<UIButton*>(canvas.GetRoot()->AddChild(std::move(btn)));

    auto field = std::make_unique<UIInputField>("NameInput");
    field->Layout().anchor = UIAnchor::TopLeft();
    field->Layout().offset = UIMargin(20.0f, 80.0f, 0.0f, 0.0f);
    field->Layout().width  = UISizeValue::Pixels(200.0f);
    field->Layout().height = UISizeValue::Pixels(32.0f);
    auto* fieldPtr = static_cast<UIInputField*>(canvas.GetRoot()->AddChild(std::move(field)));

    auto bar = std::make_unique<UIProgressBar>("HP");
    bar->SetRange(0.0f, 200.0f);
    bar->SetValue(50.0f);
    DT_EXPECT_NEAR(bar->GetNormalized(), 0.25f, 0.001f);

    canvas.UpdateLayout();

    SDL_Event down{};
    down.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
    down.button.button = 1;
    down.button.x = 50.0f;
    down.button.y = 35.0f;
    DT_EXPECT_TRUE(canvas.ProcessSDLEvent(down));
    DT_EXPECT_TRUE(btnPtr->IsFocused());

    SDL_Event up{};
    up.type = SDL_EVENT_MOUSE_BUTTON_UP;
    up.button.button = 1;
    up.button.x = 50.0f;
    up.button.y = 35.0f;
    DT_EXPECT_TRUE(canvas.ProcessSDLEvent(up));
    DT_EXPECT_TRUE(clicked);

    // Tab focus to input field and type text
    SDL_Event tab{};
    tab.type = SDL_EVENT_KEY_DOWN;
    tab.key.key = SDLK_TAB;
    DT_EXPECT_TRUE(canvas.ProcessSDLEvent(tab));
    DT_EXPECT_TRUE(fieldPtr->IsFocused());

    SDL_Event textEv{};
    textEv.type = SDL_EVENT_TEXT_INPUT;
    textEv.text.text = "Lacrima";
    DT_EXPECT_TRUE(canvas.ProcessSDLEvent(textEv));
    DT_EXPECT_EQ(fieldPtr->GetText(), std::string("Lacrima"));
}
