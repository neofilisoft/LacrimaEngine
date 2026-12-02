// Copyright Neofilisoft. All Rights Reserved.
#include "editor/export/BuildTool.h"
#include "core/filesystem/FileSystem.h"
#include "core/filesystem/PakArchive.h"
#include "editor/core/EditorContext.h"
#include "core/logging/Logger.h"

#include <imgui.h>
#include <cstdlib>
#include <sstream>
#include <filesystem>
#include <array>
#include <cstdio>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace lacrima::editor
{
    struct ProcessResult
    {
        std::string output;
        bool succeeded = false;
    };

    static ProcessResult ExecCapture(const std::string& executable, const std::vector<std::string>& arguments)
    {
        ProcessResult result;
#ifdef _WIN32
        auto quoteArgument = [](const std::wstring& argument)
        {
            std::wstring quoted(L"\"");
            size_t backslashCount = 0;
            for (const wchar_t character : argument)
            {
                if (character == L'\\')
                {
                    ++backslashCount;
                }
                else if (character == L'\"')
                {
                    quoted.append(backslashCount * 2 + 1, L'\\');
                    quoted.push_back(L'\"');
                    backslashCount = 0;
                }
                else
                {
                    quoted.append(backslashCount, L'\\');
                    backslashCount = 0;
                    quoted.push_back(character);
                }
            }
            quoted.append(backslashCount * 2, L'\\');
            quoted.push_back(L'\"');
            return quoted;
        };

        std::wstring commandLine = quoteArgument(std::filesystem::path(executable).wstring());
        for (const std::string& argument : arguments)
        {
            commandLine.push_back(L' ');
            commandLine += quoteArgument(std::filesystem::path(argument).wstring());
        }

        SECURITY_ATTRIBUTES attributes{};
        attributes.nLength = sizeof(attributes);
        attributes.bInheritHandle = TRUE;
        HANDLE readPipe = nullptr;
        HANDLE writePipe = nullptr;
        if (!CreatePipe(&readPipe, &writePipe, &attributes, 0)
            || !SetHandleInformation(readPipe, HANDLE_FLAG_INHERIT, 0))
        {
            if (readPipe) CloseHandle(readPipe);
            if (writePipe) CloseHandle(writePipe);
            result.output = "[error: could not create process output pipe]";
            return result;
        }

        STARTUPINFOW startupInfo{};
        startupInfo.cb = sizeof(startupInfo);
        startupInfo.dwFlags = STARTF_USESTDHANDLES;
        startupInfo.hStdOutput = writePipe;
        startupInfo.hStdError = writePipe;
        startupInfo.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
        PROCESS_INFORMATION processInfo{};
        if (!CreateProcessW(nullptr, commandLine.data(), nullptr, nullptr, TRUE, 0, nullptr, nullptr, &startupInfo, &processInfo))
        {
            CloseHandle(readPipe);
            CloseHandle(writePipe);
            result.output = "[error: could not launch process]";
            return result;
        }

        CloseHandle(writePipe);
        std::array<char, 256> buffer{};
        DWORD bytesRead = 0;
        while (ReadFile(readPipe, buffer.data(), static_cast<DWORD>(buffer.size() - 1), &bytesRead, nullptr) && bytesRead > 0)
        {
            result.output.append(buffer.data(), bytesRead);
        }
        CloseHandle(readPipe);
        const DWORD waitResult = WaitForSingleObject(processInfo.hProcess, INFINITE);
        DWORD exitCode = 1;
        result.succeeded = waitResult == WAIT_OBJECT_0 && GetExitCodeProcess(processInfo.hProcess, &exitCode) && exitCode == 0;
        CloseHandle(processInfo.hThread);
        CloseHandle(processInfo.hProcess);
#else
        int pipeFds[2]{};
        if (pipe(pipeFds) != 0)
        {
            result.output = "[error: could not create process output pipe]";
            return result;
        }

        const pid_t processId = fork();
        if (processId < 0)
        {
            close(pipeFds[0]);
            close(pipeFds[1]);
            result.output = "[error: could not launch process]";
            return result;
        }
        if (processId == 0)
        {
            dup2(pipeFds[1], STDOUT_FILENO);
            dup2(pipeFds[1], STDERR_FILENO);
            close(pipeFds[0]);
            close(pipeFds[1]);

            std::vector<char*> argv;
            argv.reserve(arguments.size() + 2);
            argv.push_back(const_cast<char*>(executable.c_str()));
            for (const std::string& argument : arguments)
                argv.push_back(const_cast<char*>(argument.c_str()));
            argv.push_back(nullptr);
            execvp(executable.c_str(), argv.data());
            _exit(127);
        }

        close(pipeFds[1]);
        std::array<char, 256> buffer{};
        ssize_t bytesRead = 0;
        while ((bytesRead = read(pipeFds[0], buffer.data(), buffer.size())) > 0)
            result.output.append(buffer.data(), static_cast<size_t>(bytesRead));
        close(pipeFds[0]);
        int status = 0;
        result.succeeded = waitpid(processId, &status, 0) == processId
            && WIFEXITED(status) && WEXITSTATUS(status) == 0;
#endif
        return result;
    }

    BuildTool::BuildTool()
        : EditorPanel("Build Tool")
    {
    }

    void BuildTool::Init(EditorContext& ctx)
    {
        (void)ctx;
        m_config.projectRoot = std::filesystem::current_path().string();
        m_config.outputDir   = (std::filesystem::current_path() / "dist").string();
    }

    void BuildTool::Shutdown()
    {
        CancelBuild();
    }

    void BuildTool::StartBuild()
    {
        if (m_buildRunning.load()) return;
        m_buildLog.clear();
        m_buildSucceeded = false;
        m_buildRunning.store(true);
        m_buildThread = std::thread(&BuildTool::RunBuildThread, this);
    }

    void BuildTool::CancelBuild()
    {
        m_buildRunning.store(false);
        if (m_buildThread.joinable())
            m_buildThread.join();
    }

    void BuildTool::RunBuildThread()
    {
        auto log = [this](const std::string& msg)
        {
            m_buildLog.push_back(msg);
            LACRIMA_LOG_INFO(LogCategory::Core, "[BuildTool] {}", msg);
        };

        log("Build started.");

        // Step 1: Cook assets
        if (m_config.cookAssets)
        {
            log("[Cook] Scanning for source assets...");
            namespace fs = std::filesystem;
            std::filesystem::path assetDir = std::filesystem::path(m_config.projectRoot) / "assets";
            if (!std::filesystem::exists(assetDir))
            {
                assetDir = FileSystem::GetEngineAssetDir();
            }

            if (std::filesystem::exists(assetDir))
            {
                for (const auto& entry : std::filesystem::recursive_directory_iterator(assetDir))
                {
                    if (!m_buildRunning.load()) { log("[Cook] Cancelled."); return; }

                    std::string ext = entry.path().extension().string();
                    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

                    std::string cookerType;
                    if      (ext == ".png" || ext == ".jpg") cookerType = "texture";
                    else if (ext == ".glb" || ext == ".gltf") cookerType = "mesh";
                    else if (ext == ".vert" || ext == ".frag") cookerType = "shader";

                    if (cookerType.empty()) continue;

                    std::filesystem::path inputPath  = entry.path();
                    std::filesystem::path outputPath = inputPath;
                    outputPath.replace_extension(".asset");

                    log("[Cook] " + inputPath.filename().string());
                    const ProcessResult result = ExecCapture("LacrimaCooker", {
                        "-i", inputPath.string(), "-o", outputPath.string(), "-t", cookerType });
                    if (!result.output.empty())
                        log("  " + result.output);
                    if (!result.succeeded)
                    {
                        log("[Cook] Failed.");
                        m_buildRunning.store(false);
                        return;
                    }
                }

                // Pack cooked assets into <outputDir>/game.pak
                std::filesystem::create_directories(m_config.outputDir);
                const std::string pakOut = (std::filesystem::path(m_config.outputDir) / "game.pak").string();
                PakWriter pakWriter;
                if (pakWriter.AddDirectory("assets", assetDir.string(), true) && pakWriter.WriteToFile(pakOut))
                {
                    log("[Pak] Packed " + std::to_string(pakWriter.EntryCount()) + " assets -> " + pakOut);
                }
            }
            else
            {
                log("[Cook] Asset directory not found: " + assetDir.string());
            }
        }

        if (!m_buildRunning.load()) { log("Cancelled."); return; }

        // Step 2: Configure cmake (Shipping strips editor & dev instrumentation)
        std::string buildType = m_config.debugBuild ? "Debug" : "Shipping";
        std::string buildDir  = (std::filesystem::path(m_config.projectRoot) / "build_dist").string();

        log("[CMake] Configuring project (" + buildType + ").");
        const ProcessResult configureResult = ExecCapture("cmake", {
            "-S", m_config.projectRoot,
            "-B", buildDir,
            "-DCMAKE_BUILD_TYPE=" + buildType,
            "-DLACRIMA_BUILD_EDITOR=OFF",
            "-DLACRIMA_BUILD_TESTS=OFF"
        });
        log(configureResult.output);
        if (!configureResult.succeeded)
        {
            log("[CMake] Configuration failed.");
            m_buildRunning.store(false);
            return;
        }

        if (!m_buildRunning.load()) { log("Cancelled."); return; }

        // Step 3: Build
        log("[Build] Building project.");
        const ProcessResult buildResult = ExecCapture("cmake", { "--build", buildDir, "--config", buildType, "--", "-j4" });
        log(buildResult.output);
        if (!buildResult.succeeded)
        {
            log("[Build] Failed.");
            m_buildRunning.store(false);
            return;
        }

        if (!m_buildRunning.load()) { log("Cancelled."); return; }

        // Step 4: Install / Copy to output dir
        std::filesystem::create_directories(m_config.outputDir);
        log("[Install] Installing build output.");
        const ProcessResult installResult = ExecCapture("cmake", { "--install", buildDir, "--prefix", m_config.outputDir });
        log(installResult.output);
        if (!installResult.succeeded)
        {
            log("[Install] Failed.");
            m_buildRunning.store(false);
            return;
        }

        m_buildSucceeded = true;
        log("Build complete -> " + m_config.outputDir);
        m_buildRunning.store(false);
    }

    void BuildTool::Construct(EditorContext& ctx)
    {
        (void)ctx;
        ImGui::Begin("Build Tool", &m_isOpen);

        ImGui::SeparatorText("Build Configuration");

        // Platform selector
        const char* platforms[] = { "Windows x64 (.exe)", "Linux x64 (ELF)" };
        int platformIdx = static_cast<int>(m_config.platform);
        if (ImGui::Combo("Target Platform", &platformIdx, platforms, 2))
            m_config.platform = static_cast<TargetPlatform>(platformIdx);

        ImGui::Checkbox("Debug Build", &m_config.debugBuild);
        ImGui::Checkbox("Cook Assets Before Build", &m_config.cookAssets);

        char outputBuf[512];
        strncpy(outputBuf, m_config.outputDir.c_str(), sizeof(outputBuf) - 1);
        if (ImGui::InputText("Output Directory", outputBuf, sizeof(outputBuf)))
            m_config.outputDir = outputBuf;

        ImGui::Separator();

        bool running = IsBuildRunning();

        if (running)
        {
            ImGui::BeginDisabled();
            ImGui::Button("[Build & Export]");
            ImGui::EndDisabled();
            ImGui::SameLine();
            if (ImGui::Button("Cancel")) CancelBuild();

            // Spinner animation
            static float spinAngle = 0.0f;
            spinAngle += ImGui::GetIO().DeltaTime * 4.0f;
            ImGui::SameLine();
            ImGui::Text("[...] Building (%.0f)", spinAngle);
        }
        else
        {
            if (ImGui::Button("[Build & Export]"))
                StartBuild();

            if (!m_buildLog.empty())
            {
                ImGui::SameLine();
                ImGui::TextColored(m_buildSucceeded
                                   ? ImVec4(0.2f, 1.0f, 0.3f, 1.0f)
                                   : ImVec4(1.0f, 0.4f, 0.4f, 1.0f),
                                   m_buildSucceeded ? "OK" : "FAILED");
            }
        }

        ImGui::Separator();
        ImGui::SeparatorText("Build Log");

        ImGui::Checkbox("Auto-scroll", &m_autoScroll);
        ImGui::BeginChild("##buildlog", ImVec2(0, 0), false, ImGuiWindowFlags_HorizontalScrollbar);

        for (const auto& line : m_buildLog)
            ImGui::TextUnformatted(line.c_str());

        if (m_autoScroll)
            ImGui::SetScrollHereY(1.0f);

        ImGui::EndChild();
        ImGui::End();
    }
}


