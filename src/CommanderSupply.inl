#include "CommanderSupply.h"

namespace Commander
{
static float Ground(float,float);
// The engine stores characters and statistics in parallel, fixed-size arrays.
static int firstExtra=600, endExtra=600;
int Capacity(int count)
{
    return NetGame::IsEnabled()?count:count+extraCapacity(count,rosterLimit);
}
void StartRoster()
{
    firstExtra=Character::sCharacterLimit;
    endExtra=Character::sCharacterCount;
    if (NetGame::IsEnabled()) endExtra=firstExtra;
    if (endExtra>firstExtra+rosterLimit) endExtra=firstExtra+rosterLimit;
    LOG(LogRender,Inform,"C3.2 roster native=%d slots=%d",firstExtra,endExtra-firstExtra);
}
bool Extra(Character* c)
{
    if (!c || firstExtra>=endExtra) return false;
    int i=Character::GetIndex(c);
    return i>=firstExtra && i<endExtra;
}
int ActiveExtras(int team)
{
    int count=0;
    for(int i=firstExtra;i<Character::sCharacterLimit && i<endExtra;++i)
    {
        auto* c=Character::GetPtr(i);
        if (c->mUnit && c->GetTeamNumber()==team) ++count;
    }
    return count;
}
static bool reusable(Character* c,int team)
{
    return c->GetTeamNumber()==team && !c->mUnit && !c->mRemote && !c->mVehicle && !c->IsPlayer();
}
static int available(int team)
{
    if (team<1 || team>2) return 0;
    auto* t=Team::GetPtr(team);
    if (!t || !t->GetClassPtr(0)) return 0;
    int n=endExtra-Character::sCharacterLimit;
    if (n<0) n=0;
    if (n>t->GetMemberLimit()-t->mMemberCount) n=t->GetMemberLimit()-t->mMemberCount;
    for(int i=firstExtra;i<Character::sCharacterLimit && i<endExtra;++i)
        if (reusable(Character::GetPtr(i),team)) ++n;
    return n;
}
namespace Supply
{
static Request infantry, vehicle;
static int placing;
static bool validDrop, autoSelect;
static PblVector3 preview, squadDrop, armorDrop;

static PblVector3 slot(PblVector3 p,int i,float radius)
{
    p.x+=(i&1)?radius:-radius;
    p.z+=(i&2)?radius:-radius;
    p.y=Ground(p.x,p.z);
    return p;
}

static bool clearSite(const PblVector3& p,float radius)
{
    const float edge=(RedTerrain::_iPointsPerDimension-2)*RedTerrain::_fMetersPerPoint;
    const float x=p.x+RedTerrain::_fTerrainCenterX,z=p.z+RedTerrain::_fTerrainCenterZ;
    if (x<=radius || z<=radius || x>=edge-radius || z>=edge-radius) return false;
    if (BoundaryManager::Instance() && BoundaryManager::Instance()->IsOutOfBounds(p)) return false;
    float water;
    if (RedWater::GetWaterHeight(p,water) && water>p.y+.15f) return false;
    GameObject* obj[1];
    return !CollisionManager::GetObjectsInRange(p+PblVector3(0,1,0),radius,obj,1,nullptr,0x3a);
}

static bool allowedDrop(PblVector3 p,bool armor)
{
    if (!clearSite(p,armor?4.f:.8f)) return false;
    for(int i=0;i<4;++i)
    {
        auto q=slot(p,i,armor?4.f:1.6f);
        if (fabsf(q.y-p.y)>(armor?1.25f:.8f) || !clearSite(q,.8f)) return false;
    }
    return true;
}
static int chosen=-1;
static unsigned recruits[4];
static int received;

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
    placing=0; autoSelect=false; infantry={}; vehicle={}; chosen=-1; received=0;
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
    if (!armor)
    {
        if (available(team)<4) { placing=0; notify("Need 4 free RTS slots"); return; }
        if (infantry.pending()) return;
        infantry.team=team;
        infantry.remaining=4;
        infantry.deadline=GameLoop::GetMissionTime()+5;
        squadDrop=preview;
        received=0;
    }
    else
    {
        auto* cp=post(chosen,team);
        if (!cp || !pads(cp,team)) { notify("No vehicle pad here"); return; }
        if (!vehicle.begin(chosen,cp->GetGameObject()->GetHandleId(),team,1,GameLoop::GetMissionTime()))
        { notify("Already queued"); return; }
        armorDrop=preview;
        retryAt=0;
    }
    placing=0;
    notify(armor?"Vehicle requested":"Squad requested");
    LOG(LogRender,Inform,"Sandbox target %.1f %.1f %.1f",preview.x,preview.y,preview.z);
}
}

// Spawn on a simulation turn. Never modify the roster from a render callback.
void Deploy()
{
    using namespace Supply;
#ifdef BF2_COMMANDER_SMOKE
    if (NetGame::GetTurnNumber()==430 && ActiveExtras(1)==rosterLimit)
    {
        for(int i=0;i<4;++i)
        {
            auto* c=Character::GetPtr(firstExtra+8+i);
            if (c && c->mUnit) c->mUnit->GetGameObject()->SetCurHealth(0,true,nullptr);
        }
    }
#endif
    if (!infantry.pending()) return;
    const int team=infantry.team;
    if (team!=localTeam() || GameLoop::IsGameOver() || GameLoop::GetMissionTime()>=infantry.deadline)
    {
        infantry.cancel();
        notify("Squad request expired");
        return;
    }
    auto* t=Team::GetPtr(team);
    if (!t || !t->mbAllowAISpawn || available(team)<infantry.remaining) return;
    while (infantry.pending())
    {
        const auto target=slot(squadDrop,received,1.6f);
        if (!clearSite(target,.8f) || EntitySoldier::sMemoryPool.IsFull()) return;
        Character* c=nullptr;
        for(int i=firstExtra;i<Character::sCharacterLimit && i<endExtra;++i)
        {
            auto* candidate=Character::GetPtr(i);
            if (reusable(candidate,team)) { c=candidate; break; }
        }
        if (!c)
        {
            const int index=Character::sCharacterLimit;
            if (index>=endExtra || index>=Character::sCharacterCount) return;
            unsigned short name[64]={};
            t->GenerateRandomName(name,team);
            t->CreateCharacter(name,-1);
            c=Character::GetPtr(index);
            if (!c) return;
            c->mTeamPtr=t;
        }
        c->mDelayTimer=0;
        c->mOutOfBoundsTimer=-1;
        c->mTakeoverFirstTime=false;
        c->mCarriedFlagPtr=nullptr;
        c->mCPHold=nullptr;
        c->SelectClass(0);
        AI::AIGoalManager::Instance()->ReassignIfNeeded(c);
        PblMatrix transform;
        transform.SetRotateY(0);
        transform.SetTranslation(target+PblVector3(0,.2f,0));
        c->Spawn(transform);
        if (!c->mUnit) return;
        recruits[received++]=c->mUnit->GetGameObject()->GetHandleId();
        infantry.delivered();
        LOG(LogRender,Inform,"C3.2 character=%d nativeAlive=%d extraAlive=%d free=%d",Character::GetIndex(c),
            t->GetMemberActive()-ActiveExtras(team),ActiveExtras(team),available(team));
    }
    autoSelect=true;
    notify("Squad deployed");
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
        if (GameLoop::GetMissionTime()<retryAt || !allowedDrop(armorDrop,true)) return true;
        const int before=pad->mTrackerList.GetCount();
        const bool previous=pad->mSpawnTrigger;
        const float timer=pad->mSpawnTimer;
        pad->mSpawnTrigger=true;
        pad->mSpawnTimer=0;
        // Only the pending build uses the target. Restore the map pad for ordinary respawns.
        const auto saved=pad->mMatrix;
        // RedRegion has a registered lifetime. Never copy the region itself.
        const auto bounds=pad->mSpawnRegion.mMatrix;
        const auto size=pad->mSpawnRegion.mSize;
        const auto type=pad->mSpawnRegion.mType;
        pad->mMatrix.SetTranslation(armorDrop);
        pad->UpdateSpawn(dt);
        pad->mMatrix=saved;
        pad->mSpawnRegion.mMatrix=bounds;
        pad->mSpawnRegion.mSize=size;
        pad->mSpawnRegion.mType=type;
        if (pad->mTrackerList.GetCount()>before)
        {
#ifdef BF2_COMMANDER_SMOKE
            for (PblList<VehicleSpawn::VehicleTracker>::Itor it(pad->mTrackerList);it;++it)
            {
                GameObject* obj=it->mVehicle;
                if (!obj) continue;
                const auto pos=obj->GetMatrix()[3];
                LOG(LogRender,Inform,"Sandbox vehicle %.1f %.1f %.1f",pos.x,pos.y,pos.z);
            }
#endif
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
