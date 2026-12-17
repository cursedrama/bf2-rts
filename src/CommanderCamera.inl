#include "CommanderRig.h"
#include "Entity.h"
#include "EntitySoldier.h"
#include "GameLoop.h"
#include "RedEngineFL/Application/RedTerrain.h"
#include "RedEngineFL/input/pc/pcRedInputManager.h"

extern bool gAppActive;

namespace Commander
{
static CommanderRig rig;
static Controllable* deployment;

void Reset()
{
    rig = CommanderRig{};
    deployment = nullptr;
}

bool Blocks(const Controllable* owner)
{
    return (rig.active || rig.waitForRelease) && owner == deployment && !NetGame::IsEnabled();
}

static float Ground(float x, float z)
{
    const float cell = RedTerrain::_fMetersPerPoint;
    const float limit = (RedTerrain::_iPointsPerDimension - 2) * cell;
    return RedTerrain::GetInterpolatedHeight(
        Clamp(x + RedTerrain::_fTerrainCenterX, cell, limit) - RedTerrain::_fTerrainCenterX,
        Clamp(z + RedTerrain::_fTerrainCenterZ, cell, limit) - RedTerrain::_fTerrainCenterZ);
}

void Update(RedCamera* camera, float dt, bool chase, bool scoped)
{
    if (NetGame::IsEnabled() || NetGame::GetNumLocalPlayers() != 1)
    {
        Reset();
        return;
    }
    RedKeyboard* keys = RedInputManager::GetKeyboard(0);
    RedMouse* mouse = RedInputManager::GetMouse(0);
    if (!keys || !keys->m_connected || !mouse)
    {
        Reset();
        return;
    }
#ifdef BF2_COMMANDER_SMOKE
    static int step = 0;
    bool toggle = false;
#else
    bool toggle = keys->IsKeyDown(DIK_F6);
    if (!toggle && !rig.active && !rig.waitForRelease)
    {
        rig.held = false;
        return;
    }
#endif
    Character* player = NetGame::GetLocalPlayer(0);
    Controllable* unit = player && !player->mRemote && !player->mVehicle ? player->mUnit : nullptr;
    const bool allowed = chase && !scoped && !GameLoop::IsGameOver() && unit &&
        unit->GetGameObject() && unit->GetGameObject()->IsAlive() &&
        unit->GetEntity() && unit->GetEntity()->IsRtti(EntitySoldier::rttiHashEntitySoldier) &&
        (!deployment || deployment == unit) && RedTerrain::_puiHeight &&
        RedTerrain::_iPointsPerDimension > 3;
#ifdef BF2_COMMANDER_SMOKE
    if (allowed && dt > 0) ++step;
    toggle = step == 15 || step == 75;
#endif
    const bool wasActive = rig.active;
    const bool move = keys->IsKeyDown(DIK_W) || keys->IsKeyDown(DIK_S) ||
                      keys->IsKeyDown(DIK_A) || keys->IsKeyDown(DIK_D);
#ifdef BF2_COMMANDER_SMOKE
    const bool input = true;
#else
    const bool input = gAppActive && !GameLoop::sPauseMode;
#endif
    if (!input && allowed) { rig.held = toggle; return; }
    rig.toggle(toggle, allowed, move || (mouse->m_uiDownButtons & 7));
    if (!rig.active)
    {
        if (wasActive) LOG(LogRender, Inform, "Commander: returned to native camera");
        if (!rig.waitForRelease) deployment = nullptr;
        return;
    }
    if (!wasActive)
    {
        deployment = unit;
        const PblVector3 pos = unit->GetGameObject()->GetMatrix().GetTranslation();
        const PblVector3 back = camera->GetMatrix().GetZAxis();
        rig.x = pos.x;
        rig.z = pos.z;
        rig.yaw = PblCrtAtan2F(back.x, back.z);
        rig.distance = 55;
        LOG(LogRender, Inform, "Commander: aerial view at %.2f %.2f", rig.x, rig.z);
    }
    if (input && dt > 0)
    {
#ifdef BF2_COMMANDER_SMOKE
        rig.pan(dt, 1, 0, 2, step == 45 ? 120 : 0);
#else
        rig.pan(dt, keys->IsKeyDown(DIK_W) - keys->IsKeyDown(DIK_S),
                keys->IsKeyDown(DIK_D) - keys->IsKeyDown(DIK_A),
                (mouse->m_uiDownButtons & 4) ? float(mouse->m_dX) : 0.0f, mouse->m_dZ);
#endif
    }
    const float cell = RedTerrain::_fMetersPerPoint;
    const float extent = (RedTerrain::_iPointsPerDimension - 2) * cell;
    rig.x = Clamp(rig.x, cell - RedTerrain::_fTerrainCenterX, extent - RedTerrain::_fTerrainCenterX);
    rig.z = Clamp(rig.z, cell - RedTerrain::_fTerrainCenterZ, extent - RedTerrain::_fTerrainCenterZ);
    PblMatrix view;
    view.SetRotateX(-0.96f);
    view.RotateY(rig.yaw);
    PblVector3 eye = PblVector3(rig.x, Ground(rig.x, rig.z) + 1.0f, rig.z) + view[2] * rig.distance;
    const float floorY = Ground(eye.x, eye.z) + 4.0f;
    if (eye.y < floorY) eye.y = floorY;
    view.SetTranslation(eye);
    camera->SetMatrix(view);
    camera->SetZoom(1.0f);
}
}
