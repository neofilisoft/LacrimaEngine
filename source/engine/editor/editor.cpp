// Copyright Neofilisoft. All Rights Reserved.
#include "editor/editor.h"
#include "editor/core/EditorEntityUtils.h"
#include "world/world/SimulationWorld.h"
#include "core/filesystem/FileSystem.h"
#include "core/jobs/JobSystem.h"
#include "core/logging/Logger.h"
#include <imgui_internal.h>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>
#endif

// Core
#include "editor/core/EditorPanel.h"
// Panels
#include "editor/scene/SceneOutliner.h"
#include "editor/scene/PlacePanel.h"
#include "editor/scene/PropertyInspector.h"
#include "editor/scene/WorldSettingsPanel.h"
#include "editor/scene/ViewportPanel.h"
#include "editor/scene/ToolbarPanel.h"
#include "editor/texture/ContentBrowser.h"
#include "editor/profiling/LogConsole.h"
#include "editor/profiling/StatsPanel.h"
#include "editor/export/BuildTool.h"

#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_internal.h>

namespace lacrima::editor
{
    Editor::Editor() = default;
    Editor::~Editor() { Shutdown(); }

    void Editor::Init(lacrima::sim::SimulationWorld* world)
    {
        if (m_initialized) return;

        m_ctx.SetWorld(world);

        // Register all panels
        auto addPanel = [&](std::shared_ptr<EditorPanel> p)
        {
            p->Init(m_ctx);
            m_panels.push_back(std::move(p));
        };

        addPanel(std::make_shared<SceneOutliner>());
        addPanel(std::make_shared<PlacePanel>());
        addPanel(std::make_shared<PropertyInspector>());
        addPanel(std::make_shared<WorldSettingsPanel>());
        addPanel(std::make_shared<ViewportPanel>());
        addPanel(std::make_shared<ToolbarPanel>());
        addPanel(std::make_shared<ContentBrowser>());
        addPanel(std::make_shared<LogConsole>());
        addPanel(std::make_shared<StatsPanel>());
        addPanel(std::make_shared<BuildTool>());

        m_initialized = true;
    }

    void Editor::SetupStyle()
    {
        ImGuiStyle& style = ImGui::GetStyle();
        ImVec4* colors = style.Colors;

        if (m_ctx.Theme() == EditorTheme::Light)
        {
            ImGui::StyleColorsLight(&style);
            colors[ImGuiCol_WindowBg]         = ImVec4(0.949f, 0.957f, 0.973f, 1.00f); // #f2f4f8
            colors[ImGuiCol_ChildBg]          = ImVec4(0.949f, 0.957f, 0.973f, 1.00f);
            colors[ImGuiCol_MenuBarBg]        = ImVec4(0.886f, 0.902f, 0.925f, 1.00f); // #e2e6ec
            colors[ImGuiCol_Border]           = ImVec4(0.773f, 0.800f, 0.847f, 1.00f); // #c5ccd8
            colors[ImGuiCol_FrameBg]          = ImVec4(0.886f, 0.902f, 0.925f, 1.00f);
            colors[ImGuiCol_Header]           = ImVec4(0.788f, 0.890f, 0.945f, 1.00f); // #c9e3f1
            colors[ImGuiCol_HeaderHovered]    = ImVec4(0.720f, 0.850f, 0.920f, 1.00f);
            colors[ImGuiCol_HeaderActive]     = ImVec4(0.122f, 0.498f, 0.659f, 1.00f); // #1f7fa8
            colors[ImGuiCol_Button]           = ImVec4(0.902f, 0.914f, 0.941f, 1.00f); // #e6e9f0
            colors[ImGuiCol_ButtonHovered]    = ImVec4(0.788f, 0.890f, 0.945f, 1.00f);
            colors[ImGuiCol_ButtonActive]     = ImVec4(0.122f, 0.498f, 0.659f, 1.00f);
            colors[ImGuiCol_Tab]              = ImVec4(0.886f, 0.902f, 0.925f, 1.00f);
            colors[ImGuiCol_TabHovered]       = ImVec4(0.788f, 0.890f, 0.945f, 1.00f);
            colors[ImGuiCol_TabActive]        = ImVec4(0.949f, 0.957f, 0.973f, 1.00f);
            colors[ImGuiCol_TitleBg]          = ImVec4(0.886f, 0.902f, 0.925f, 1.00f);
            colors[ImGuiCol_TitleBgActive]    = ImVec4(0.902f, 0.914f, 0.941f, 1.00f);
            colors[ImGuiCol_CheckMark]        = ImVec4(0.122f, 0.498f, 0.659f, 1.00f);
        }
        else
        {
            ImGui::StyleColorsDark(&style);
            colors[ImGuiCol_Text]             = ImVec4(0.835f, 0.855f, 0.894f, 1.00f); // #d5dae4
            colors[ImGuiCol_TextDisabled]     = ImVec4(0.522f, 0.565f, 0.647f, 1.00f); // #8590a5
            colors[ImGuiCol_WindowBg]         = ImVec4(0.106f, 0.122f, 0.161f, 1.00f); // #1b1f29
            colors[ImGuiCol_ChildBg]          = ImVec4(0.106f, 0.122f, 0.161f, 1.00f);
            colors[ImGuiCol_PopupBg]          = ImVec4(0.145f, 0.165f, 0.212f, 0.98f); // #252a36
            colors[ImGuiCol_MenuBarBg]        = ImVec4(0.071f, 0.082f, 0.110f, 1.00f); // #12151c
            colors[ImGuiCol_Border]           = ImVec4(0.196f, 0.224f, 0.282f, 1.00f); // #323948
            colors[ImGuiCol_FrameBg]          = ImVec4(0.071f, 0.082f, 0.110f, 1.00f);
            colors[ImGuiCol_Header]           = ImVec4(0.153f, 0.267f, 0.337f, 1.00f); // #274456
            colors[ImGuiCol_HeaderHovered]    = ImVec4(0.145f, 0.165f, 0.212f, 1.00f);
            colors[ImGuiCol_HeaderActive]     = ImVec4(0.310f, 0.702f, 0.851f, 1.00f); // #4fb3d9
            colors[ImGuiCol_Button]           = ImVec4(0.145f, 0.165f, 0.212f, 1.00f);
            colors[ImGuiCol_ButtonHovered]    = ImVec4(0.196f, 0.224f, 0.282f, 1.00f);
            colors[ImGuiCol_ButtonActive]     = ImVec4(0.153f, 0.267f, 0.337f, 1.00f);
            colors[ImGuiCol_TitleBg]          = ImVec4(0.071f, 0.082f, 0.110f, 1.00f);
            colors[ImGuiCol_TitleBgActive]    = ImVec4(0.106f, 0.122f, 0.161f, 1.00f);
            colors[ImGuiCol_Tab]              = ImVec4(0.071f, 0.082f, 0.110f, 1.00f);
            colors[ImGuiCol_TabHovered]       = ImVec4(0.145f, 0.165f, 0.212f, 1.00f);
            colors[ImGuiCol_TabActive]        = ImVec4(0.106f, 0.122f, 0.161f, 1.00f);
            colors[ImGuiCol_Separator]        = ImVec4(0.196f, 0.224f, 0.282f, 1.00f);
            colors[ImGuiCol_CheckMark]        = ImVec4(0.310f, 0.702f, 0.851f, 1.00f);
        }

        style.WindowRounding    = 3.0f;
        style.FrameRounding     = 3.0f;
        style.TabRounding       = 2.0f;
        style.ScrollbarRounding = 3.0f;
        style.FramePadding      = ImVec2(6, 4);
        style.ItemSpacing       = ImVec2(6, 4);
    }

    void Editor::Construct()
    {
        if (!m_initialized) return;

        if (!m_styleInitialized || m_ctx.ConsumeThemeDirty())
        {
            SetupStyle();
            m_styleInitialized = true;
        }
        if (m_ctx.ConsumeSaveSceneRequest())
        {
            ActionSaveScene();
        }

        if (!m_projectLoaded)
        {
            m_home.Init();
            if (m_home.Construct(m_ctx))
            {
                m_projectLoaded = true;
                const std::string& projPath = m_home.GetCurrentProjectPath();
                if (!projPath.empty())
                {
                    std::filesystem::path p(projPath);
                    std::filesystem::path assetsPath = p / "assets";
                    if (std::filesystem::exists(assetsPath))
                    {
                        lacrima::FileSystem::Get().SetContentRoot(assetsPath.string());
                    }
                    else
                    {
                        lacrima::FileSystem::Get().SetContentRoot(p.string());
                    }

                    // Refresh Content Browser to project assets
                    for (auto& panel : m_panels)
                    {
                        if (panel->Title() == "Content Browser")
                        {
                            if (auto cb = std::dynamic_pointer_cast<ContentBrowser>(panel))
                            {
                                cb->SetRootPath(lacrima::FileSystem::Get().GetContentRoot());
                            }
                        }
                    }
                }
            }
            return;
        }

        BuildDockSpace();

        // Draw all panels unless viewport is fullscreen
        if (m_ctx.IsViewportFullscreen())
        {
            // Only draw viewport in fullscreen mode
            for (auto& panel : m_panels)
            {
                if (panel->Title() == "Viewport")
                    panel->Construct(m_ctx);
            }
        }
        else
        {
            for (auto& panel : m_panels)
            {
                if (panel->IsOpen())
                    panel->Construct(m_ctx);
            }
        }
    }

    void Editor::ActionNewScene()
    {
        if (m_ctx.IsInPIE()) m_ctx.PIEStop();
        if (auto* world = m_ctx.EditorWorld())
        {
            world->Clear();
            m_ctx.ClearSelection();
            m_ctx.ClearUndoHistory();
            m_ctx.SetCurrentScenePath("");
            m_ctx.SetSceneDirty(false);
            LACRIMA_LOG_INFO(LogCategory::Core, "Editor: Created new empty scene.");
        }
    }

    void Editor::ActionOpenScene()
    {
        if (m_ctx.IsInPIE()) m_ctx.PIEStop();
#ifdef _WIN32
        char filename[MAX_PATH] = "";
        OPENFILENAMEA ofn{};
        ofn.lStructSize = sizeof(ofn);
        ofn.lpstrFilter = "Lacrima Scene (*.lscene)\0*.lscene\0All Files (*.*)\0*.*\0";
        ofn.lpstrFile   = filename;
        ofn.nMaxFile    = MAX_PATH;
        ofn.Flags       = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
        if (GetOpenFileNameA(&ofn))
        {
            if (auto* world = m_ctx.EditorWorld())
            {
                if (world->LoadFromFile(filename))
                {
                    m_ctx.ClearSelection();
                    m_ctx.ClearUndoHistory();
                    m_ctx.SetCurrentScenePath(filename);
                    m_ctx.SetSceneDirty(false);
                    LACRIMA_LOG_INFO(LogCategory::Core, "Editor: Loaded scene '%s'", filename);
                }
                else
                {
                    LACRIMA_LOG_ERROR(LogCategory::Core, "Editor: Failed to load scene '%s'", filename);
                }
            }
        }
#endif
    }

    void Editor::ActionSaveScene()
    {
        if (m_ctx.CurrentScenePath().empty())
        {
            ActionSaveSceneAs();
            return;
        }
        if (auto* world = m_ctx.EditorWorld())
        {
            if (world->SaveToFile(m_ctx.CurrentScenePath()))
            {
                m_ctx.SetSceneDirty(false);
                LACRIMA_LOG_INFO(LogCategory::Core, "Editor: Saved scene '%s'", m_ctx.CurrentScenePath().c_str());
            }
            else
            {
                LACRIMA_LOG_ERROR(LogCategory::Core, "Editor: Failed to save scene '%s'", m_ctx.CurrentScenePath().c_str());
            }
        }
    }

    void Editor::ActionSaveSceneAs()
    {
#ifdef _WIN32
        char filename[MAX_PATH] = "scene.lscene";
        OPENFILENAMEA ofn{};
        ofn.lStructSize = sizeof(ofn);
        ofn.lpstrFilter = "Lacrima Scene (*.lscene)\0*.lscene\0All Files (*.*)\0*.*\0";
        ofn.lpstrDefExt = "lscene";
        ofn.lpstrFile   = filename;
        ofn.nMaxFile    = MAX_PATH;
        ofn.Flags       = OFN_EXPLORER | OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR;
        if (GetSaveFileNameA(&ofn))
        {
            m_ctx.SetCurrentScenePath(filename);
            ActionSaveScene();
        }
#endif
    }

    void Editor::DrawMenuBar()
    {
        if (ImGui::BeginMainMenuBar())
        {
            if (ImGui::BeginMenu("File"))
            {
                if (ImGui::MenuItem("New Scene", "Ctrl+N"))      ActionNewScene();
                if (ImGui::MenuItem("Open Scene", "Ctrl+O"))     ActionOpenScene();
                if (ImGui::MenuItem("Save", "Ctrl+S"))           ActionSaveScene();
                if (ImGui::MenuItem("Save As...", "Ctrl+Shift+S")) ActionSaveSceneAs();
                ImGui::Separator();
                if (ImGui::MenuItem("New Project"))  { m_projectLoaded = false; }
                if (ImGui::MenuItem("Open Project")) { m_projectLoaded = false; }
                if (ImGui::MenuItem("Save Project")) { ActionSaveScene(); }
                ImGui::Separator();
                if (ImGui::MenuItem("Exit"))
                {
                    SDL_Event quitEvent{};
                    quitEvent.type = SDL_EVENT_QUIT;
                    SDL_PushEvent(&quitEvent);
                }
                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("Edit"))
            {
                if (ImGui::MenuItem("Undo", "Ctrl+Z", false, m_ctx.CanUndo()))
                    m_ctx.Undo();
                if (ImGui::MenuItem("Redo", "Ctrl+Y", false, m_ctx.CanRedo()))
                    m_ctx.Redo();
                ImGui::Separator();
                bool hasSel = m_ctx.HasSelection();
                if (ImGui::MenuItem("Duplicate Selected", "Ctrl+D", false, hasSel))
                    DuplicateEntityWithUndo(m_ctx, m_ctx.SelectedEntity());
                if (ImGui::MenuItem("Delete Selected", "Del", false, hasSel))
                    DeleteEntityWithUndo(m_ctx, m_ctx.SelectedEntity());
                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("Project"))
            {
                const std::string& projPath = m_home.GetCurrentProjectPath();
                ImGui::TextDisabled("Path: %s", projPath.empty() ? "(None)" : projPath.c_str());
                ImGui::Separator();
#ifdef _WIN32
                if (ImGui::MenuItem("Open Content Folder", nullptr, false, !FileSystem::Get().GetContentRoot().empty()))
                {
                    ShellExecuteA(nullptr, "open", FileSystem::Get().GetContentRoot().c_str(), nullptr, nullptr, SW_SHOWDEFAULT);
                }
#endif
                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("Component"))
            {
                if (ImGui::MenuItem("Create Empty Entity")) CreateEntityWithUndo(m_ctx, EntityPreset::Empty);
                if (ImGui::MenuItem("Create Mesh Entity"))  CreateEntityWithUndo(m_ctx, EntityPreset::Mesh);
                if (ImGui::MenuItem("Create Sprite 2D"))    CreateEntityWithUndo(m_ctx, EntityPreset::Sprite2D);
                if (ImGui::MenuItem("Create Camera Rig"))   CreateEntityWithUndo(m_ctx, EntityPreset::CameraArm);
                if (ImGui::MenuItem("Create Nav Agent"))    CreateEntityWithUndo(m_ctx, EntityPreset::NavAgent);
                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("Jobs"))
            {
                ImGui::Text("Worker Threads: %u", JobSystem::Get().WorkerCount());
                ImGui::TextDisabled("TaskGraph: Ready");
                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("Window"))
            {
                for (auto& panel : m_panels)
                {
                    ImGui::MenuItem(panel->Title().c_str(), nullptr, &panel->IsOpen());
                }
                ImGui::Separator();
                bool fullscreen = m_ctx.IsViewportFullscreen();
                if (ImGui::MenuItem("Viewport Fullscreen", "F11", fullscreen))
                    m_ctx.ToggleViewportFullscreen();
                if (ImGui::MenuItem("Reset Layout"))
                    m_dockLayoutBuilt = false;
                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("Build"))
            {
                for (auto& panel : m_panels)
                {
                    if (panel->Title() == "Build Tool")
                    {
                        if (ImGui::MenuItem("Open Build Tool"))
                            panel->IsOpen() = true;
                    }
                }
                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("Help"))
            {
                if (ImGui::MenuItem("About Lacrima Engine"))
                    m_showAboutModal = true;
                ImGui::EndMenu();
            }

            // Right-aligned current scene indicator
            std::string sceneLabel = m_ctx.CurrentScenePath().empty()
                ? "Untitled Scene"
                : std::filesystem::path(m_ctx.CurrentScenePath()).filename().string();
            if (m_ctx.IsSceneDirty()) sceneLabel += "*";
            float textW = ImGui::CalcTextSize(sceneLabel.c_str()).x;
            ImGui::SameLine(ImGui::GetWindowWidth() - textW - 16.0f);
            ImGui::TextDisabled("%s", sceneLabel.c_str());

            ImGui::EndMainMenuBar();
        }

        if (m_showAboutModal)
        {
            ImGui::OpenPopup("About Lacrima Engine");
            m_showAboutModal = false;
        }
        if (ImGui::BeginPopupModal("About Lacrima Engine", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::Text("Lacrima Engine v0.6.0");
            ImGui::Separator();
            ImGui::Text("Vulkan 1.3 + SDL3 + Sparse-Set ECS + Lua + Jolt/Box2D");
            ImGui::TextDisabled("Copyright Neofilisoft. All Rights Reserved.");
            ImGui::Spacing();
            if (ImGui::Button("Close", ImVec2(120, 0)))
                ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }

        // Keyboard shortcuts
        ImGuiIO& io = ImGui::GetIO();
        if (!io.WantCaptureKeyboard)
        {
            if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Z)) m_ctx.Undo();
            if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Y)) m_ctx.Redo();
            if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_N)) ActionNewScene();
            if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_O)) ActionOpenScene();
            if (io.KeyCtrl && io.KeyShift && ImGui::IsKeyPressed(ImGuiKey_S)) ActionSaveSceneAs();
            else if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_S)) ActionSaveScene();
            if (ImGui::IsKeyPressed(ImGuiKey_F11)) m_ctx.ToggleViewportFullscreen();
        }
    }

        void Editor::BuildDockSpace()
    {
        static bool opt_fullscreen = true;
        static bool opt_padding = false;
        static ImGuiDockNodeFlags dockspace_flags = ImGuiDockNodeFlags_PassthruCentralNode;

        const ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGuiWindowFlags window_flags = ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoDocking;
        if (opt_fullscreen)
        {
            ImGui::SetNextWindowPos(viewport->WorkPos);
            ImGui::SetNextWindowSize(viewport->WorkSize);
            ImGui::SetNextWindowViewport(viewport->ID);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
            window_flags |= ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove;
            window_flags |= ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;
        }

        if (dockspace_flags & ImGuiDockNodeFlags_PassthruCentralNode)
            window_flags |= ImGuiWindowFlags_NoBackground;

        if (!opt_padding)
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));

        ImGui::Begin("LacrimaEditorDockSpace", nullptr, window_flags);

        if (!opt_padding)
            ImGui::PopStyleVar();

        if (opt_fullscreen)
            ImGui::PopStyleVar(2);

        ImGuiIO& io = ImGui::GetIO();
        if (io.ConfigFlags & ImGuiConfigFlags_DockingEnable)
        {
            ImGuiID dockspace_id = ImGui::GetID("MyDockSpace");
            ImGui::DockSpace(dockspace_id, ImVec2(0.0f, 0.0f), dockspace_flags);

            if (!m_dockLayoutBuilt)
            {
                m_dockLayoutBuilt = true;
                ImGui::DockBuilderRemoveNode(dockspace_id);
                ImGui::DockBuilderAddNode(dockspace_id, dockspace_flags | ImGuiDockNodeFlags_DockSpace);
                ImGui::DockBuilderSetNodeSize(dockspace_id, viewport->WorkSize);

                ImGuiID dock_main_id = dockspace_id;
                ImGuiID dock_left_id  = ImGui::DockBuilderSplitNode(dock_main_id, ImGuiDir_Left,  0.20f, nullptr, &dock_main_id);
                ImGuiID dock_right_id = ImGui::DockBuilderSplitNode(dock_main_id, ImGuiDir_Right, 0.25f, nullptr, &dock_main_id);
                ImGuiID dock_down_id  = ImGui::DockBuilderSplitNode(dock_main_id, ImGuiDir_Down,  0.30f, nullptr, &dock_main_id);
                ImGuiID dock_up_id    = ImGui::DockBuilderSplitNode(dock_main_id, ImGuiDir_Up,    0.05f, nullptr, &dock_main_id);

                // Dock windows using EXACT titles declared in panel ImGui::Begin calls
                ImGui::DockBuilderDockWindow("Outliner", dock_left_id);
                ImGui::DockBuilderDockWindow("Place", dock_left_id);
                ImGui::DockBuilderDockWindow("Inspector", dock_right_id);
                ImGui::DockBuilderDockWindow("World", dock_right_id);
                ImGui::DockBuilderDockWindow("Content Browser", dock_down_id);
                ImGui::DockBuilderDockWindow("Console", dock_down_id);
                ImGui::DockBuilderDockWindow("Stats", dock_down_id);
                ImGui::DockBuilderDockWindow("Build Tool", dock_down_id);
                ImGui::DockBuilderDockWindow("Toolbar", dock_up_id);
                ImGui::DockBuilderDockWindow("Viewport", dock_main_id);

                ImGui::DockBuilderFinish(dockspace_id);
            }
        }

        DrawMenuBar();

        if (m_ctx.IsInPIE())
        {
            const ImVec2 p0 = viewport->Pos;
            const ImVec2 p1(p0.x + viewport->Size.x, p0.y + viewport->Size.y);
            ImGui::GetForegroundDrawList()->AddRect(p0, p1, IM_COL32(255, 154, 60, 255), 0.0f, 0, 3.0f);
        }

        ImGui::End();
    }

    void Editor::Shutdown()
    {
        if (!m_initialized) return;
        for (auto& panel : m_panels)
            panel->Shutdown();
        m_panels.clear();
        m_initialized = false;
    }

    void Editor::OnDropFile(const std::string& path)
    {
        LACRIMA_LOG_INFO(LogCategory::Core, "Editor: File dropped: %s", path.c_str());

        try {
            std::filesystem::path srcPath(path);
            if (!std::filesystem::exists(srcPath)) return;

            // Copy to asset directory
            std::filesystem::path assetDir = std::filesystem::current_path() / "source" / "engine" / "asset";
            if (!std::filesystem::exists(assetDir))
            {
                std::filesystem::create_directories(assetDir);
            }

            std::filesystem::path destPath = assetDir / srcPath.filename();
            std::filesystem::copy_file(srcPath, destPath, std::filesystem::copy_options::overwrite_existing);

            LACRIMA_LOG_INFO(LogCategory::Core, "Editor: Successfully imported asset to %s", destPath.string().c_str());

            // Find ContentBrowser and refresh it
            for (auto& panel : m_panels)
            {
                if (panel->Title() == "Content Browser")
                {
                    if (auto cb = std::dynamic_pointer_cast<ContentBrowser>(panel))
                    {
                        cb->RefreshEntries();
                    }
                }
            }
        }
        catch (const std::exception& e)
        {
            LACRIMA_LOG_ERROR(LogCategory::Core, "Editor: Failed to import dropped file: %s", e.what());
        }
    }
}








