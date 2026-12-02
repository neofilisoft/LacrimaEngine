// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "editor/core/EditorContext.h"
#include "simulation/world/SimulationWorld.h"
#include "simulation/spatial/NameComponent.h"
#include "simulation/spatial/TransformComponent.h"
#include "simulation/animation/VisualComponent.h"
#include "simulation/sprite/Sprite2DComponent.h"
#include "simulation/navigation/NavAgentComponent.h"
#include "simulation/spatial/SpringArmComponent.h"
#include "simulation/spatial/LODComponent.h"

#include <memory>
#include <optional>
#include <string>

namespace lacrima::editor
{
    struct EntitySnapshot
    {
        std::optional<sim::NameComponent>      name;
        std::optional<sim::TransformComponent> transform;
        std::optional<sim::VisualComponent>    visual;
        std::optional<sim::Sprite2DComponent>  sprite;
        std::optional<sim::NavAgentComponent>  navAgent;
        std::optional<sim::SpringArmComponent> springArm;
        std::optional<sim::LODComponent>       lod;
    };

    inline std::string GetEntityDisplayName(sim::SimulationWorld& world, Entity e)
    {
        if (const auto* nc = world.Names().Get(e))
        {
            if (nc->name[0] != '\0')
                return std::string(nc->name);
        }
        return "Entity #" + std::to_string(e.index);
    }

    inline EntitySnapshot CaptureEntitySnapshot(sim::SimulationWorld& world, Entity e)
    {
        EntitySnapshot snap;
        if (const auto* c = world.Names().Get(e))      snap.name = *c;
        if (const auto* c = world.Transforms().Get(e)) snap.transform = *c;
        if (const auto* c = world.Visuals().Get(e))    snap.visual = *c;
        if (const auto* c = world.Sprites().Get(e))    snap.sprite = *c;
        if (const auto* c = world.NavAgents().Get(e))  snap.navAgent = *c;
        if (const auto* c = world.SpringArms().Get(e)) snap.springArm = *c;
        if (const auto* c = world.LODs().Get(e))       snap.lod = *c;
        return snap;
    }

    inline void ApplyEntitySnapshot(sim::SimulationWorld& world, Entity dst, const EntitySnapshot& snap)
    {
        if (snap.name)      world.Names().Add(dst, *snap.name);
        if (snap.transform) world.Transforms().Add(dst, *snap.transform);
        if (snap.visual)    world.Visuals().Add(dst, *snap.visual);
        if (snap.sprite)    world.Sprites().Add(dst, *snap.sprite);
        if (snap.navAgent)  world.NavAgents().Add(dst, *snap.navAgent);
        if (snap.springArm) world.SpringArms().Add(dst, *snap.springArm);
        if (snap.lod)       world.LODs().Add(dst, *snap.lod);
    }

    enum class EntityPreset
    {
        Empty,
        Mesh,
        Sprite2D,
        CameraArm,
        NavAgent
    };

    inline void CreateEntityWithUndo(EditorContext& ctx, EntityPreset preset)
    {
        sim::SimulationWorld* world = ctx.World();
        if (!world) return;

        EntitySnapshot snap;
        sim::NameComponent nc{};
        sim::TransformComponent tr{};
        const Vec3 focal = ctx.Camera().GetFocalPoint();
        tr.x = focal.x;
        tr.y = focal.y;
        tr.z = focal.z;
        snap.transform = tr;

        switch (preset)
        {
            case EntityPreset::Empty:
                nc.SetName("Empty Entity");
                break;
            case EntityPreset::Mesh:
            {
                nc.SetName("Mesh Entity");
                sim::VisualComponent vis{};
                vis.visualId = StringID("mesh");
                vis.color[0] = 0.75f; vis.color[1] = 0.78f; vis.color[2] = 0.85f; vis.color[3] = 1.0f;
                snap.visual = vis;
                break;
            }
            case EntityPreset::Sprite2D:
            {
                nc.SetName("Sprite2D");
                snap.sprite = sim::Sprite2DComponent{};
                break;
            }
            case EntityPreset::CameraArm:
            {
                nc.SetName("Camera Rig");
                snap.springArm = sim::SpringArmComponent{};
                break;
            }
            case EntityPreset::NavAgent:
            {
                nc.SetName("Nav Agent");
                sim::VisualComponent vis{};
                vis.visualId = StringID("agent");
                vis.color[0] = 0.25f; vis.color[1] = 0.75f; vis.color[2] = 0.45f; vis.color[3] = 1.0f;
                snap.visual = vis;
                snap.navAgent = sim::NavAgentComponent{};
                break;
            }
        }
        snap.name = nc;

        auto tracked = std::make_shared<Entity>();
        auto execute = [&ctx, world, snap, tracked]()
        {
            Entity e = world->CreateEntity();
            ApplyEntitySnapshot(*world, e, snap);
            *tracked = e;
            ctx.Select(e);
            ctx.SetSceneDirty(true);
        };
        auto undo = [&ctx, world, tracked]()
        {
            if (!tracked->IsNull())
            {
                if (ctx.SelectedEntity() == *tracked)
                    ctx.ClearSelection();
                world->DestroyEntity(*tracked);
                *tracked = Entity{};
                ctx.SetSceneDirty(true);
            }
        };

        if (ctx.Mode() == EditorMode::Edit)
            ctx.ExecuteCommand({ "Create Entity", execute, undo });
        else
            execute();
    }

    inline void DuplicateEntityWithUndo(EditorContext& ctx, Entity src)
    {
        sim::SimulationWorld* world = ctx.World();
        if (!world || src.IsNull()) return;

        EntitySnapshot snap = CaptureEntitySnapshot(*world, src);
        if (snap.name)
        {
            std::string dupName = std::string(snap.name->GetName()) + " (Copy)";
            snap.name->SetName(dupName);
        }
        else
        {
            sim::NameComponent nc{};
            nc.SetName(GetEntityDisplayName(*world, src) + " (Copy)");
            snap.name = nc;
        }
        if (snap.transform)
        {
            snap.transform->x += 1.0f;
        }

        auto tracked = std::make_shared<Entity>();
        auto execute = [&ctx, world, snap, tracked]()
        {
            Entity e = world->CreateEntity();
            ApplyEntitySnapshot(*world, e, snap);
            *tracked = e;
            ctx.Select(e);
            ctx.SetSceneDirty(true);
        };
        auto undo = [&ctx, world, tracked]()
        {
            if (!tracked->IsNull())
            {
                if (ctx.SelectedEntity() == *tracked)
                    ctx.ClearSelection();
                world->DestroyEntity(*tracked);
                *tracked = Entity{};
                ctx.SetSceneDirty(true);
            }
        };

        if (ctx.Mode() == EditorMode::Edit)
            ctx.ExecuteCommand({ "Duplicate Entity", execute, undo });
        else
            execute();
    }

    inline void DeleteEntityWithUndo(EditorContext& ctx, Entity target)
    {
        sim::SimulationWorld* world = ctx.World();
        if (!world || target.IsNull()) return;

        EntitySnapshot snap = CaptureEntitySnapshot(*world, target);
        auto tracked = std::make_shared<Entity>(target);

        auto execute = [&ctx, world, tracked]()
        {
            if (!tracked->IsNull())
            {
                if (ctx.SelectedEntity() == *tracked)
                    ctx.ClearSelection();
                world->DestroyEntity(*tracked);
                *tracked = Entity{};
                ctx.SetSceneDirty(true);
            }
        };
        auto undo = [&ctx, world, snap, tracked]()
        {
            Entity e = world->CreateEntity();
            ApplyEntitySnapshot(*world, e, snap);
            *tracked = e;
            ctx.Select(e);
            ctx.SetSceneDirty(true);
        };

        if (ctx.Mode() == EditorMode::Edit)
            ctx.ExecuteCommand({ "Delete Entity", execute, undo });
        else
            execute();
    }
}
