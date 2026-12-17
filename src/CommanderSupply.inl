#include "CommanderSupply.h"

namespace Commander
{
static float Ground(float,float);
static bool driver[rosterLimit];
static unsigned newVehicle;
static PblHandle<GameObject> fleet[fleetLimit];
static unsigned serial;

void VehiclePools()
{
    if (NetGame::IsEnabled()) return;
    for (auto& h:fleet) h=nullptr;
    serial=0;
    // Geonosis Conquest omits the Republic tank from ScriptInit's side list.
    const char* tank="rep_hover_fightertank";
    const unsigned hash=PblHash(tank);
    if (!_stricmp(GameLoop::mMissionScript,"geo1c_con") && !EntityClass::Find(hash))
        LoadUtil::ReadDataFile("SIDE\\rep.lvl",nullptr,0,&hash,1,&tank);
    // ScriptInit has assigned the map's pool sizes. Preserve those allocations.
    for (auto label:{"EntityHover","MountedTurret","PassengerSlot","Aimer"})
        if (auto* pool=MemoryPool::Find(label))
            pool->SetCount(pool->GetCount()+fleetLimit*(!strcmp(label,"EntityHover")?1:2));
}

static int fleetFree()
{
    int n=0;
    for (auto& h:fleet)
    {
        GameObject* obj=h;
        if (!obj || !obj->IsAlive()) ++n;
    }
    return n;
}

struct Model { Team::Side side; const char* name; const char* label; };
static const Model* modelFor(int team,int index)
{
    static const Model models[]={
        {Team::side_Republic,"rep_hover_fightertank","TX-130"},
        {Team::side_Republic,"rep_hover_barcspeeder","BARC"},
        {Team::side_CIS,"cis_hover_aat","AAT"},
        {Team::side_CIS,"cis_hover_stap","STAP"},
        {Team::side_Empire,"imp_hover_fightertank","TX-130T"},
        {Team::side_Empire,"imp_hover_speederbike","Speeder"},
        {Team::side_Alliance,"all_hover_combatspeeder","Speeder"}
    };
    auto* t=Team::GetPtr(team);
    if (!t) return nullptr;
    for (const auto& m:models)
    {
        if (m.side!=t->GetSide()) continue;
        auto* cls=EntityClass::Find(PblHash(m.name));
        if (cls && cls->IsRtti(EntityHoverClass::rttiHashEntityHoverClass) && index--==0) return &m;
    }
    return nullptr;
}
// The engine stores characters and statistics in parallel, fixed-size arrays.
static int firstExtra=600, endExtra=600;
int Capacity(int count)
{
    return NetGame::IsEnabled()?count:count+extraCapacity(count,rosterLimit);
}
void StartRoster()
{
    for (bool& role:driver) role=false;
    newVehicle=0;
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
static int available(int team,bool crew=false)
{
    if (team<1 || team>2) return 0;
    auto* t=Team::GetPtr(team);
    if (!t || !t->GetClassPtr(0)) return 0;
    int n=endExtra-Character::sCharacterLimit;
    if (n<0) n=0;
    if (n>t->GetMemberLimit()-t->mMemberCount) n=t->GetMemberLimit()-t->mMemberCount;
    int room=crew?fleetLimit:infantryLimit;
    for(int i=firstExtra;i<Character::sCharacterLimit && i<endExtra;++i)
    {
        auto* c=Character::GetPtr(i);
        if (reusable(c,team)) ++n;
        else if (driver[i-firstExtra]==crew) --room;
    }
    return n<room?n:room;
}
namespace Supply
{
static Request infantry, vehicle;
static int squadChoice, vehicleChoice, catalogueTeam, page;
static bool folded;

static bool isInfantry(Team* t,int index)
{
    auto* cls=t?t->GetClassPtr(index):nullptr;
    return cls && !cls->mHeroFlag && cls->IsRtti(EntitySoldierClass::rttiHashEntitySoldierClass);
}

static const char* factionName(Team::Side side)
{
    switch (side)
    {
    case Team::side_Republic: return "REPUBLIC";
    case Team::side_CIS: return "CIS";
    case Team::side_Empire: return "EMPIRE";
    case Team::side_Alliance: return "REBELS";
    default: return "LOCAL";
    }
}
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

static const char* message="";
static float until;
static unsigned heldKeys;

static void notify(const char* text)
{
    message=text;
    until=GameLoop::GetMissionTime()+3;
    LOG(LogRender, Inform, "C3: %s",text);
}

static void reset()
{
    newVehicle=0; placing=0; autoSelect=false; infantry={}; vehicle={}; chosen=-1; received=0;
    heldKeys=0; until=0; catalogueTeam=0; folded=false; page=0;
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

static Character* spawnSoldier(int team,const PblVector3& target,bool crew,int classIndex=0)
{
    auto* t=Team::GetPtr(team);
    if (!t || !t->mbAllowAISpawn || available(team,crew)<1 || EntitySoldier::sMemoryPool.IsFull()) return nullptr;
    Character* c=nullptr;
    for(int i=firstExtra;i<Character::sCharacterLimit && i<endExtra;++i)
    {
        auto* candidate=Character::GetPtr(i);
        if (reusable(candidate,team)) { c=candidate; break; }
    }
    if (!c)
    {
        const int index=Character::sCharacterLimit;
        if (index>=endExtra || index>=Character::sCharacterCount) return nullptr;
        unsigned short name[64]={};
        t->GenerateRandomName(name,team);
        t->CreateCharacter(name,-1);
        c=Character::GetPtr(index);
        if (!c) return nullptr;
        c->mTeamPtr=t;
    }
    c->mDelayTimer=0;
    c->mOutOfBoundsTimer=-1;
    c->mTakeoverFirstTime=false;
    c->mCarriedFlagPtr=nullptr;
    c->mCPHold=nullptr;
    c->SelectClass(classIndex);
    AI::AIGoalManager::Instance()->ReassignIfNeeded(c);
    PblMatrix transform;
    transform.SetRotateY(0);
    transform.SetTranslation(target+PblVector3(0,.2f,0));
    c->Spawn(transform);
    if (!c->mUnit) return nullptr;
    driver[Character::GetIndex(c)-firstExtra]=crew;
    return c;
}

static bool assignDriver(GameObject* obj,int team)
{
    auto* seat=obj->GetControllable();
    if (!seat || !seat->IsPilotable() || seat->GetPilot()) return false;
    auto* c=spawnSoldier(team,obj->GetMatrix()[3],true);
    if (!c) return false;
    auto* soldier=static_cast<EntitySoldier*>(c->mUnit->GetEntity());
    if (!soldier->EnterControllable(seat) || seat->GetPilot()!=c->mUnit) return false;
    LOG(LogRender,Inform,"C3.4 driver=%d vehicle=%u infantryFree=%d",Character::GetIndex(c),obj->GetHandleId(),available(team));
    return true;
}

static void buildVehicle()
{
    if (!vehicle.pending()) return;
    const int team=vehicle.team;
    if (!vehicle.valid(localTeam(),GameLoop::GetMissionTime()) || GameLoop::IsGameOver())
    { vehicle.cancel(); notify("Vehicle request expired"); return; }
    const auto* model=modelFor(team,vehicle.choice);
    if (!model || !fleetFree() || !allowedDrop(armorDrop,true))
    { vehicle.cancel(); notify("Vehicle site unavailable"); return; }
    if (!available(team,true) || EntitySoldier::sMemoryPool.IsFull())
    { vehicle.cancel(); notify("No driver available"); return; }
    auto* cls=EntityClass::Find(PblHash(model->name));
    EntityDesc desc;
    desc.mMatrix.SetTranslation(armorDrop);
    char name[40];
    do {
        snprintf(name,sizeof(name),"commander_hover_%u",++serial);
        desc.mNameId=PblHash(name);
    } while (EntityEx::Find(desc.mNameId));
    StringDB::Store(desc.mNameId,name);
    auto* entity=cls->Build(desc);
    vehicle.cancel();
    if (!entity) { notify("Vehicle pool full"); return; }
    auto* obj=entity->GetGameObject();
    obj->SetTeam(team);
    obj->SetPerceivedTeam(team);
    obj->SetOwningTeam(team);
    obj->Init();
    for (auto& h:fleet)
    {
        GameObject* old=h;
        if (!old || !old->IsAlive()) { h=obj; break; }
    }
    const auto pos=obj->GetMatrix()[3];
    LOG(LogRender,Inform,"C3.3 %s id=%u team=%d pos=%.1f %.1f %.1f free=%d",model->name,
        obj->GetHandleId(),team,pos.x,pos.y,pos.z,fleetFree());
    if (assignDriver(obj,team))
    {
        newVehicle=obj->GetHandleId();
        notify("Driver ready");
    }
    else notify("Vehicle uncrewed");
}

static void request(bool armor,int team)
{
    if (!armor)
    {
        if (available(team)<4) { placing=0; notify("Need 4 free RTS slots"); return; }
        if (!isInfantry(Team::GetPtr(team),squadChoice) || !infantry.begin(team,4,GameLoop::GetMissionTime(),squadChoice)) return;
        squadDrop=preview;
        received=0;
    }
    else
    {
        if (!modelFor(team,vehicleChoice) || !fleetFree() || !vehicle.begin(team,1,GameLoop::GetMissionTime(),vehicleChoice)) return;
        armorDrop=preview;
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
    buildVehicle();

    if (!infantry.pending()) return;
    const int team=infantry.team;
    if (!infantry.valid(localTeam(),GameLoop::GetMissionTime()) || GameLoop::IsGameOver())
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
        if (!isInfantry(t,infantry.choice)) { infantry.cancel(); notify("Class unavailable"); return; }
        auto* c=spawnSoldier(team,target,false,infantry.choice);
        if (!c) return;
        LOG(LogRender,Inform,"C4 squad team=%d requested=%d actual=%d",team,infantry.choice,c->mClassIndex);
        recruits[received++]=c->mUnit->GetGameObject()->GetHandleId();
        infantry.delivered();
        LOG(LogRender,Inform,"C3.2 character=%d nativeAlive=%d extraAlive=%d free=%d",Character::GetIndex(c),
            t->GetMemberActive()-ActiveExtras(team),ActiveExtras(team),available(team));
    }
    autoSelect=true;
    notify("Squad deployed");
}
}
