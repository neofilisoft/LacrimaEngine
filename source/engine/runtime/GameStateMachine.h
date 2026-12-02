// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "core/platform/Types.h"
#include "core/string/StringID.h"

#include <memory>
#include <string>
#include <vector>

namespace lacrima
{
    class EventBus;

    class IGameState
    {
    public:
        virtual ~IGameState() = default;

        virtual StringID GetStateId() const = 0;
        virtual const std::string& GetName() const = 0;

        virtual void OnEnter() {}
        virtual void OnExit() {}
        virtual void OnPause() {}
        virtual void OnResume() {}
        virtual void OnUpdate(f64 deltaSeconds) { (void)deltaSeconds; }

        // If true, states underneath this one continue receiving OnUpdate (e.g. transparent HUD overlay).
        virtual bool AllowsBackgroundUpdate() const { return false; }
    };

    struct GameStateChangedEvent
    {
        StringID previousStateId;
        StringID currentStateId;
    };

    class GameStateMachine
    {
    public:
        explicit GameStateMachine(EventBus* eventBus = nullptr);
        ~GameStateMachine();

        void SetEventBus(EventBus* eventBus) { m_eventBus = eventBus; }

        // Deferred state transitions applied safely during ProcessPendingTransitions().
        void PushState(std::unique_ptr<IGameState> state);
        void PopState();
        void SwitchState(std::unique_ptr<IGameState> state);
        void ClearStates();

        void Update(f64 deltaSeconds);
        void ProcessPendingTransitions();

        IGameState* GetCurrentState() const;
        usize GetStackDepth() const { return m_stack.size(); }
        bool IsEmpty() const { return m_stack.empty(); }
        bool HasState(StringID stateId) const;

    private:
        enum class TransitionKind : u8
        {
            Push,
            Pop,
            Switch,
            Clear
        };

        struct PendingTransition
        {
            TransitionKind kind;
            std::unique_ptr<IGameState> state;
        };

        void ApplyTransition(PendingTransition& tr);

        EventBus* m_eventBus = nullptr;
        std::vector<std::unique_ptr<IGameState>> m_stack;
        std::vector<PendingTransition> m_pending;
    };
}
