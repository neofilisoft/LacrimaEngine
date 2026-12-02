// Copyright Neofilisoft. All Rights Reserved.
#include "runtime/GameStateMachine.h"

#include "core/logging/Logger.h"
#include "runtime/EventBus.h"

namespace lacrima
{
    GameStateMachine::GameStateMachine(EventBus* eventBus)
        : m_eventBus(eventBus)
    {
    }

    GameStateMachine::~GameStateMachine()
    {
        while (!m_stack.empty())
        {
            m_stack.back()->OnExit();
            m_stack.pop_back();
        }
        m_pending.clear();
    }

    void GameStateMachine::PushState(std::unique_ptr<IGameState> state)
    {
        if (!state) return;
        m_pending.push_back({ TransitionKind::Push, std::move(state) });
    }

    void GameStateMachine::PopState()
    {
        m_pending.push_back({ TransitionKind::Pop, nullptr });
    }

    void GameStateMachine::SwitchState(std::unique_ptr<IGameState> state)
    {
        if (!state) return;
        m_pending.push_back({ TransitionKind::Switch, std::move(state) });
    }

    void GameStateMachine::ClearStates()
    {
        m_pending.push_back({ TransitionKind::Clear, nullptr });
    }

    void GameStateMachine::ProcessPendingTransitions()
    {
        if (m_pending.empty()) return;

        std::vector<PendingTransition> toApply;
        toApply.swap(m_pending);

        for (auto& tr : toApply)
        {
            ApplyTransition(tr);
        }
    }

    void GameStateMachine::ApplyTransition(PendingTransition& tr)
    {
        const StringID prevId = m_stack.empty() ? StringID{} : m_stack.back()->GetStateId();

        switch (tr.kind)
        {
            case TransitionKind::Push:
            {
                if (!m_stack.empty())
                {
                    m_stack.back()->OnPause();
                }
                LACRIMA_LOG_INFO(LogCategory::Core, "GameStateMachine: pushing state '{}'", tr.state->GetName());
                m_stack.push_back(std::move(tr.state));
                m_stack.back()->OnEnter();
                break;
            }
            case TransitionKind::Pop:
            {
                if (!m_stack.empty())
                {
                    LACRIMA_LOG_INFO(LogCategory::Core, "GameStateMachine: popping state '{}'", m_stack.back()->GetName());
                    m_stack.back()->OnExit();
                    m_stack.pop_back();
                    if (!m_stack.empty())
                    {
                        m_stack.back()->OnResume();
                    }
                }
                break;
            }
            case TransitionKind::Switch:
            {
                if (!m_stack.empty())
                {
                    LACRIMA_LOG_INFO(LogCategory::Core, "GameStateMachine: exiting state '{}'", m_stack.back()->GetName());
                    m_stack.back()->OnExit();
                    m_stack.pop_back();
                }
                LACRIMA_LOG_INFO(LogCategory::Core, "GameStateMachine: entering state '{}'", tr.state->GetName());
                m_stack.push_back(std::move(tr.state));
                m_stack.back()->OnEnter();
                break;
            }
            case TransitionKind::Clear:
            {
                while (!m_stack.empty())
                {
                    m_stack.back()->OnExit();
                    m_stack.pop_back();
                }
                break;
            }
        }

        const StringID currId = m_stack.empty() ? StringID{} : m_stack.back()->GetStateId();
        if (m_eventBus && prevId != currId)
        {
            m_eventBus->Publish(GameStateChangedEvent{ prevId, currId });
        }
    }

    void GameStateMachine::Update(f64 deltaSeconds)
    {
        ProcessPendingTransitions();

        if (m_stack.empty()) return;

        // Find the lowest stack index allowed to update (top state always updates).
        isize lowestUpdateIdx = static_cast<isize>(m_stack.size()) - 1;
        while (lowestUpdateIdx > 0 && m_stack[static_cast<usize>(lowestUpdateIdx)]->AllowsBackgroundUpdate())
        {
            --lowestUpdateIdx;
        }

        for (isize i = lowestUpdateIdx; i < static_cast<isize>(m_stack.size()); ++i)
        {
            m_stack[static_cast<usize>(i)]->OnUpdate(deltaSeconds);
        }

        ProcessPendingTransitions();
    }

    IGameState* GameStateMachine::GetCurrentState() const
    {
        return m_stack.empty() ? nullptr : m_stack.back().get();
    }

    bool GameStateMachine::HasState(StringID stateId) const
    {
        for (const auto& s : m_stack)
        {
            if (s && s->GetStateId() == stateId) return true;
        }
        return false;
    }
}
