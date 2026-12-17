#include "CommanderSupply.h"

namespace Commander
{
namespace Supply
{
static Request infantry, vehicle;
static int chosen=-1;
static unsigned recruits[4];
static int received;
static bool troopsReleased;
static float retryAt;
static bool padReleased[16];
static const char* message="";
static float until;
static unsigned heldKeys;

static bool reserves()
{
    static const bool enabled=GetEnvironmentVariableA("BF2_RTS_RESERVES",nullptr,0)>0;
    return enabled && GameLoop::GetMissionTime()<90.f;
}

static void notify(const char* text)
{
    message=text;
    until=GameLoop::GetMissionTime()+3;
    LOG(LogRender, Inform, "C3: %s",text);
}

static void reset()
{
    infantry={}; vehicle={}; chosen=-1; received=0; troopsReleased=false;
    for (bool& b:padReleased) b=false;
    heldKeys=0; until=0;
}

static int localTeam()
{
    if (NetGame::IsEnabled() || NetGame::GetNumLocalPlayers()!=1) return 0;
    auto* player=NetGame::GetLocalPlayer(0);
    const int team=player?player->GetTeamNumber():0;
    return team==1 || team==2 ? team : 0;
}

static CommandPost* post(int index,int team)
{
    if (index<0 || index>=16 || team<1 || team>2) return nullptr;
    auto* cp=CommandPost::GetActive(index);
    auto* obj=cp?cp->GetGameObject():nullptr;
    return obj && obj->IsAlive() && obj->GetTeam()==team && cp->CanTeamSpawnHere(team)?cp:nullptr;
}

static CommandPost* validateQueue(Request& q)
{
    if (!q.pending()) return nullptr;
    auto* cp=post(q.post,q.team);
    if (!cp || localTeam()!=q.team || GameLoop::IsGameOver() ||
        !q.valid(cp->GetGameObject()->GetTeam(),cp->GetGameObject()->GetHandleId(),GameLoop::GetMissionTime()))
    {
        q.cancel();
        notify("Request expired or post lost");
        return nullptr;
    }
    return cp;
}

static int pads(CommandPost* cp,int team,VehicleSpawn** first=nullptr,int* free=nullptr)
{
    if (free) *free=0;
    int count=0;
    for (PblList<VehicleSpawn>::Itor it(VehicleSpawn::GetVehicleSpawnList());(VehicleSpawn*)it;++it)
    {
        if ((const CommandPost*)it->mCommandPost!=cp || !it->mSpawnClass[team] || it->mSpawnCount<=0) continue;
        if (!count && first) *first=it;
        if (free && it->mTrackerList.GetCount()<it->mSpawnCount) ++*free;
        ++count;
    }
    return count;
}

static void request(bool armor,int team)
{
    auto* cp=post(chosen,team);
    if (!cp) { notify("Select a friendly post"); return; }
    Request& q=armor?vehicle:infantry;
    if (armor && !pads(cp,team)) { notify("No vehicle pad here"); return; }
    if (!q.begin(chosen,cp->GetGameObject()->GetHandleId(),team,armor?1:4,GameLoop::GetMissionTime()))
    { notify("Already queued"); return; }
    if (!armor) { received=0; troopsReleased=true; }
    else retryAt=0;
    LOG(LogRender,Inform,"C3: requested %d at post %d team %d",q.remaining,chosen,team);
}
}

// Called only after native respawn, class, team, ticket and bot limit checks.
bool RouteSpawn(Character* who,int alive,int cap)
{
    using namespace Supply;
    if (NetGame::IsEnabled() || who->IsPlayer() || who->mHeroFlag || !who->mClassPtr ||
        who->GetTeamNumber()!=localTeam() || !who->GetTeamNumber()) return false;
    if (auto* cp=validateQueue(infantry))
    {
        who->SelectPost(cp);
        return false;
    }
    return reserves() && reserveTroops(alive,cap,GameLoop::GetMissionTime(),troopsReleased);
}

void CountSpawn(Character* who,int postIndex)
{
    using namespace Supply;
    if (!infantry.pending() || who->IsPlayer() || who->mHeroFlag || !who->mUnit ||
        who->GetTeamNumber()!=infantry.team || postIndex!=infantry.post || !validateQueue(infantry)) return;
    auto* unit=who->mUnit;
    if (!unit->GetEntity()->IsRtti(EntitySoldier::rttiHashEntitySoldier)) return;
    const auto id=unit->GetGameObject()->GetHandleId();
    recruits[received++]=id;
    infantry.delivered();
    LOG(LogRender,Inform,"C3: soldier %u at post %d, %d remaining",id,postIndex,infantry.remaining);
    if (!infantry.pending()) notify("Squad deployed");
}

// Called on BF2's normal vehicle turn, only for spawners below their live cap.
bool ServicePad(VehicleSpawn* pad,float dt)
{
    using namespace Supply;
    if (NetGame::IsEnabled() || !pad->mCommandPost) return false;
    const int team=pad->mSpawnTeam;
    const int index=pad->mCommandPost->GetIndex();
    auto* cp=post(index,team);
    if (!cp || (const CommandPost*)pad->mCommandPost!=cp) return false;
    if (vehicle.pending() && validateQueue(vehicle)==cp)
    {
        if (GameLoop::GetMissionTime()<retryAt) return false;
        const int before=pad->mTrackerList.GetCount();
        const bool previous=pad->mSpawnTrigger;
        const float timer=pad->mSpawnTimer;
        pad->mSpawnTrigger=true;
        pad->mSpawnTimer=0;
        pad->UpdateSpawn(dt);
        if (pad->mTrackerList.GetCount()>before)
        {
            vehicle.delivered();
            padReleased[index]=true;
            LOG(LogRender,Inform,"C3: vehicle built at post %d, tracked %d -> %d",index,before,before+1);
            notify("Vehicle deployed");
        }
        else
        {
            pad->mSpawnTrigger=previous;
            pad->mSpawnTimer=timer;
            retryAt=GameLoop::GetMissionTime()+.5f;
        }
        return true;
    }
    if (!padReleased[index] && reserves() && (!localTeam() || localTeam()==team))
    {
        VehicleSpawn* first=nullptr;
        if (pads(cp,team,&first)>1 && pad==first) return true;
    }
    return false;
}
}
