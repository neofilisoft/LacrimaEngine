#include "TestFramework.h"

#include "audio/AudioService.h"
#include "runtime/EventBus.h"
#include "runtime/GameStateMachine.h"
#include "runtime/SceneManager.h"
#include "simulation/sequencer/Sequencer.h"

#include <string>
#include <vector>

using namespace lacrima;

namespace
{
    class TestGameState final : public IGameState
    {
    public:
        TestGameState(std::string name, std::vector<std::string>& log, bool allowBg = false)
            : m_id(name)
            , m_name(std::move(name))
            , m_log(log)
            , m_allowBg(allowBg)
        {
        }

        StringID GetStateId() const override { return m_id; }
        const std::string& GetName() const override { return m_name; }
        bool AllowsBackgroundUpdate() const override { return m_allowBg; }

        void OnEnter() override { m_log.push_back("enter:" + m_name); }
        void OnExit() override { m_log.push_back("exit:" + m_name); }
        void OnPause() override { m_log.push_back("pause:" + m_name); }
        void OnResume() override { m_log.push_back("resume:" + m_name); }
        void OnUpdate(f64) override { m_log.push_back("update:" + m_name); }

    private:
        StringID m_id;
        std::string m_name;
        std::vector<std::string>& m_log;
        bool m_allowBg = false;
    };
}

DT_TEST(Phase2_EventBusAndGameStateMachine)
{
    EventBus bus;
    u32 transitionCount = 0;
    const u64 subId = bus.Subscribe<GameStateChangedEvent>([&](const GameStateChangedEvent&) {
        ++transitionCount;
    });

    std::vector<std::string> log;
    GameStateMachine gsm(&bus);

    gsm.PushState(std::make_unique<TestGameState>("Gameplay", log));
    gsm.Update(0.016);

    gsm.PushState(std::make_unique<TestGameState>("PauseMenu", log, false));
    gsm.Update(0.016);

    gsm.PopState();
    gsm.Update(0.016);

    DT_EXPECT_EQ(transitionCount, static_cast<u32>(3));
    DT_EXPECT_EQ(gsm.GetCurrentState()->GetName(), std::string("Gameplay"));
    DT_EXPECT_TRUE(gsm.HasState(StringID("Gameplay")));
    DT_EXPECT_TRUE(!gsm.HasState(StringID("PauseMenu")));

    bus.Unsubscribe<GameStateChangedEvent>(subId);
}

DT_TEST(Phase2_SceneManager_SingleAndAdditiveFlow)
{
    EventBus bus;
    std::vector<std::string> events;
    bus.Subscribe<SceneLoadedEvent>([&](const SceneLoadedEvent& e) {
        events.push_back("loaded:" + e.sceneName);
    });
    bus.Subscribe<SceneUnloadedEvent>([&](const SceneUnloadedEvent& e) {
        events.push_back("unloaded:" + e.sceneName);
    });

    SceneManager scenes(&bus);
    scenes.SetHandlers(
        [](const SceneDescriptor&) { return true; },
        [](const SceneDescriptor&) {}
    );

    scenes.RegisterScene({ StringID("Title"), "Title", "scenes/title.scene", "" });
    scenes.RegisterScene({ StringID("Town"), "Town", "scenes/town.scene", "Loading" });
    scenes.RegisterScene({ StringID("HUD"), "HUD", "scenes/hud.scene", "" });

    DT_EXPECT_TRUE(scenes.RequestLoadScene(StringID("Title"), SceneLoadMode::Single));
    scenes.Update(0.016);
    DT_EXPECT_TRUE(scenes.IsSceneLoaded(StringID("Title")));

    DT_EXPECT_TRUE(scenes.RequestLoadScene(StringID("Town"), SceneLoadMode::Single));
    scenes.Update(0.016);
    DT_EXPECT_TRUE(!scenes.IsSceneLoaded(StringID("Title")));
    DT_EXPECT_TRUE(scenes.IsSceneLoaded(StringID("Town")));

    DT_EXPECT_TRUE(scenes.RequestLoadScene(StringID("HUD"), SceneLoadMode::Additive));
    scenes.Update(0.016);
    DT_EXPECT_TRUE(scenes.IsSceneLoaded(StringID("Town")));
    DT_EXPECT_TRUE(scenes.IsSceneLoaded(StringID("HUD")));
    DT_EXPECT_EQ(events.size(), static_cast<usize>(4));
}

DT_TEST(Phase2_CutscenePlayer_TracksAndSkip)
{
    sim::CutsceneSequence seq;
    seq.name = "Intro";
    seq.duration = 4.0f;
    seq.skippable = true;
    seq.cameraTrack = {
        { 0.0f, { 0.0f, 2.0f, -5.0f }, { 0.0f, 1.0f, 0.0f }, 60.0f, sim::KeyframeInterp::Linear },
        { 4.0f, { 0.0f, 4.0f, -10.0f }, { 0.0f, 1.0f, 0.0f }, 45.0f, sim::KeyframeInterp::Linear }
    };
    seq.subtitleTrack = {
        { 0.5f, 2.5f, "Mentor", "Welcome to Lacrima.", "" }
    };
    seq.eventTrack = {
        { 1.0f, "SpawnPortal", "gate_01" },
        { 3.5f, "EndFade", "" }
    };

    std::vector<std::string> firedEvents;
    bool finishedCalled = false;
    bool wasSkipped = false;

    sim::CutscenePlayer player;
    player.SetOnEventTrigger([&](const sim::EventCue& cue) {
        firedEvents.push_back(cue.eventName);
    });
    player.SetOnFinished([&](bool skipped) {
        finishedCalled = true;
        wasSkipped = skipped;
    });

    player.LoadSequence(std::move(seq));
    player.Play();
    DT_EXPECT_TRUE(player.LocksGameplayInput());

    player.Update(2.0f);
    const auto cam = player.EvaluateCamera();
    DT_EXPECT_TRUE(cam.valid);
    DT_EXPECT_NEAR(cam.position.y, 3.0f, 0.01f);
    DT_EXPECT_NEAR(cam.fovDegrees, 52.5f, 0.01f);

    const auto sub = player.GetActiveSubtitle();
    DT_EXPECT_TRUE(sub.has_value());
    DT_EXPECT_EQ(sub->speaker, std::string("Mentor"));
    DT_EXPECT_EQ(firedEvents.size(), static_cast<usize>(1));

    player.Skip();
    DT_EXPECT_TRUE(finishedCalled);
    DT_EXPECT_TRUE(wasSkipped);
    DT_EXPECT_EQ(firedEvents.size(), static_cast<usize>(2));
}

DT_TEST(Phase2_AudioService_MiddlewareRouting)
{
    audio::AudioService audio;
    DT_EXPECT_TRUE(audio.Initialize(audio::AudioBackendKind::Miniaudio));

    std::string stripped;
    auto* nativeBackend = audio.Router().ResolveForTarget("native://sfx/click.wav", stripped);
    DT_EXPECT_TRUE(nativeBackend != nullptr);
    DT_EXPECT_EQ(static_cast<u8>(nativeBackend->GetKind()), static_cast<u8>(audio::AudioBackendKind::Miniaudio));
    DT_EXPECT_EQ(stripped, std::string("sfx/click.wav"));

    // FMOD/CRIWARE are unavailable unless SDKs are linked; router falls back cleanly to default.
    auto* fmodBackend = audio.Router().GetBackend(audio::AudioBackendKind::FMOD);
    auto* criBackend  = audio.Router().GetBackend(audio::AudioBackendKind::CRIWARE);
    DT_EXPECT_TRUE(fmodBackend != nullptr);
    DT_EXPECT_TRUE(criBackend != nullptr);
    DT_EXPECT_TRUE(!fmodBackend->IsAvailable());
    DT_EXPECT_TRUE(!criBackend->IsAvailable());

    audio.SetBusVolume(audio::AudioBus::Music, 0.65f);
    DT_EXPECT_NEAR(audio.GetBusVolume(audio::AudioBus::Music), 0.65f, 0.001f);
    audio.Shutdown();
}
