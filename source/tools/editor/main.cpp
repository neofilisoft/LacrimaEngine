#include "../../engine/editor/editor.h"
#include "world/world/SimulationWorld.h"
#include "renderer/VulkanRenderer.h"
#include "runtime/Application.h"
#include "../../modules/lifesim/LifeSimModule.h"
#include "core/logging/Logger.h"
#include <mutex>

int main(int /*argc*/, char* /*argv*/[])
{
    lacrima::Logger::Get().AddSink(std::make_unique<lacrima::ConsoleLogSink>());
    LACRIMA_LOG_INFO(lacrima::LogCategory::Core, "LacrimaEditor starting...");

    // Create the persistent editor (authoring) world.
    lacrima::sim::SimulationWorld world(32);

    // Initialize the optional AI/Sim module.
    lacrima::lifesim::LifeSimModule lifeSim(&world);
    lifeSim.OnInit();

    // Finalize the ECS tick graph ONCE for the editor world.
    // The runtime (PIE) clone inherits the finalized graph structure from Clone().
    world.FinalizeTickGraph();

    // Create the renderer.
    lacrima::VulkanRenderer renderer;

    // Create the editor and register the persistent world as the editor world.
    lacrima::editor::Editor editor;
    editor.Init(&world);

    // Wire editor frame construct callback with camera and offscreen target sync.
    renderer.SetEditorConstructCallback([&editor, &renderer]()
    {
        // Handle viewport resize request from ViewportPanel.
        lacrima::u32 reqW = 0, reqH = 0;
        if (editor.ConsumeViewportResizeRequest(reqW, reqH))
        {
            renderer.ResizeOffscreen(reqW, reqH);
        }

        // Supply live offscreen texture descriptor set to the editor.
        editor.SetSceneTexture(reinterpret_cast<void*>(renderer.GetOffscreenDescriptorSet()));

        // Sync interactive EditorCamera matrices and sun angle with renderer UBO.
        const auto& cam = editor.Camera();
        renderer.SetCustomCamera(cam.GetPosition(), cam.GetViewMatrix(), cam.GetProjectionMatrix());
        renderer.SetSunAngleDegrees(editor.Context().SunAngle());

        // Construct all editor panels including Viewport.
        {
            std::lock_guard<std::recursive_mutex> lock(editor.Context().WorldMutex());
            editor.Construct();
        }
    });

    renderer.SetDropCallback([&editor](const std::string& path) {
        editor.OnDropFile(path);
    });

    // PIE-aware tick function:
    //   - When in Edit mode: tick nothing (editor world is not simulated).
    //   - When in Play/Stepping: tick the RUNTIME world clone.
    //   - After a Stepping tick: call ConsumePIEStepRequest() to auto-pause.
    //
    // The editor (authoring) world is NEVER ticked here; it is only read for
    // rendering and cloned into the runtime world on PIEPlay.
    lacrima::editor::EditorContext& ctx = editor.Context();

    auto tickFunc = [&ctx](lacrima::u64 tickIdx, lacrima::f64 dt_, lacrima::SimSnapshot& snap)
    {
        std::lock_guard<std::recursive_mutex> lock(ctx.WorldMutex());
        if (!ctx.ShouldTickRuntime())
        {
            if (lacrima::sim::SimulationWorld* activeWorld = ctx.World())
            {
                activeWorld->BuildRenderSnapshot(snap);
            }
            return;
        }

        lacrima::sim::SimulationWorld* runtime = ctx.RuntimeWorld();
        if (runtime)
        {
            runtime->Tick(tickIdx, dt_, snap);
        }

        // If we were in Stepping mode, flip back to Paused now that 1 tick ran.
        ctx.ConsumePIEStepRequest();
    };

    lacrima::Application app(tickFunc, renderer);
    app.Run();

    editor.Shutdown();
    LACRIMA_LOG_INFO(lacrima::LogCategory::Core, "LacrimaEditor exited cleanly.");
    return 0;
}
