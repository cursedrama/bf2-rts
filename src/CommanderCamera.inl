#ifdef BF2_COMMANDER_SMOKE
#include "Weapon.h"
#endif
#include "CommanderRig.h"
#include "Entity.h"
#include "EntitySoldier.h"
#include "GameLoop.h"
#include "RedEngineFL/Application/RedTerrain.h"
#include "RedEngineFL/input/pc/pcRedInputManager.h"

#include "CommanderSelection.h"
#include "UnitController.h"
#include "UnitAgent.h"
#include "AIUtil.h"
#include "TeamManager.h"
#include "CommandPostManager.h"
#include "EntityHover.h"
#include "LoadUtil.h"
#include "StringDB.h"
#include "RedEngineFL/Interface/RedTextElement.h"
#include "RedEngineFL/Interface/RedVectorElement.h"
UnitController* UnitControllerPtr(Controllable*);
#ifdef BF2_COMMANDER_SMOKE
namespace RedScreenShot { bool TakeScreenShot(); }
#endif
#include "RedEngineFL/Interface/RedBitmapElement.h"
#include "Team.h"
#include "AIGoalManager.h"
#include "BoundaryManager.h"
#include "RedEngineFL/Application/RedWater.h"
#include "CollisionManager.h"
#include "CommanderSupply.inl"
extern bool gAppActive;

namespace Commander
{
static CommanderRig rig;
static Controllable* deployment;

static void closeOverlay();
static void clearOrders();

void Reset()
{
    closeOverlay();
    clearOrders();
    Supply::reset();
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

#include "CommanderOrders.inl"
static void clearOrders() { for (auto& order:orders) order.active=false; activeOrders=0; }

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
    toggle = step == 15 || step == 510;
#endif
    const bool wasActive = rig.active;
    const bool move = keys->IsKeyDown(DIK_W) || keys->IsKeyDown(DIK_S) ||
                      keys->IsKeyDown(DIK_A) || keys->IsKeyDown(DIK_D);
#ifdef BF2_COMMANDER_SMOKE
    const bool input = true;
#else
    const bool input = gAppActive && !GameLoop::sPauseMode;
#endif
    if (!input && allowed)
    {
        if (hud) hud->group.Enable(false);
        if (hostiles) hostiles->group.Enable(false);
        if (panel) panel->group.Enable(false);
        dragging=false;
        lastButtons=mouse->m_uiDownButtons;
        rig.held = toggle;
        return;
    }
    rig.toggle(toggle, allowed, move || (mouse->m_uiDownButtons & 7));
    if (!rig.active)
    {
        if (wasActive) closeOverlay();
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
        rig.pitch = 0.96f;
        LOG(LogRender, Inform, "Commander: aerial view at %.2f %.2f", rig.x, rig.z);
    }
    if (input && dt > 0)
    {
#ifdef BF2_COMMANDER_SMOKE
        if (step >= 475) { rig.tilt(1); rig.pan(dt, 1, 0, 2, step == 482 ? 120 : 0); }
#else
        if (mouse->m_uiDownButtons & 4) rig.tilt(float(mouse->m_dY));
        rig.pan(dt, keys->IsKeyDown(DIK_W) - keys->IsKeyDown(DIK_S),
                keys->IsKeyDown(DIK_D) - keys->IsKeyDown(DIK_A),
                (mouse->m_uiDownButtons & 4) ? float(mouse->m_dX) : 0.0f, mouse->m_dZ);
#endif
    }
#ifdef BF2_COMMANDER_SMOKE
    // Center the scripted placement test near the opposing force.
    if (step==95)
    {
        for (int i=0;i<Character::sCharacterLimit;++i)
        {
            auto* enemy=Character::GetPtr(i);
            if (!enemy->mUnit || enemy->GetTeamNumber()!=3-player->GetTeamNumber()) continue;
            const auto pos=enemy->mUnit->GetMatrix()[3];
            rig.x=pos.x; rig.z=pos.z;
            break;
        }
    }
#endif
    const float cell = RedTerrain::_fMetersPerPoint;
    const float extent = (RedTerrain::_iPointsPerDimension - 2) * cell;
    rig.x = Clamp(rig.x, cell - RedTerrain::_fTerrainCenterX, extent - RedTerrain::_fTerrainCenterX);
    rig.z = Clamp(rig.z, cell - RedTerrain::_fTerrainCenterZ, extent - RedTerrain::_fTerrainCenterZ);
    PblMatrix view;
    view.SetRotateX(-rig.pitch);
    view.RotateY(rig.yaw);
    PblVector3 eye = PblVector3(rig.x, Ground(rig.x, rig.z) + 1.0f, rig.z) + view[2] * rig.distance;
    const float floorY = Ground(eye.x, eye.z) + 4.0f;
    if (eye.y < floorY) eye.y = floorY;
    view.SetTranslation(eye);
    camera->SetMatrix(view);
    camera->SetZoom(1.0f);
#ifdef BF2_COMMANDER_SMOKE
    interact(camera,player,mouse,keys,step);
    if (step==225) RedScreenShot::TakeScreenShot();
#else
    interact(camera,player,mouse,keys,0);
#endif
}
}
