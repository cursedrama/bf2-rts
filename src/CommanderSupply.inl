#include "CommanderSupply.h"

namespace Commander
{
static float Ground(float,float);
static bool driver[rosterLimit];
static unsigned newVehicle;
static PblHandle<GameObject> fleet[fleetLimit];
static unsigned serial;

struct Model { Team::Side side; const char* name; const char* label; float radius; };
static const Model models[]={
    {Team::side_Republic,"rep_hover_fightertank","TX-130",4.f},
    {Team::side_Republic,"rep_hover_barcspeeder","BARC",4.f},
    {Team::side_Republic,"rep_walk_oneman_atst","AT-RT",4.f},
    {Team::side_Republic,"rep_walk_atte","AT-TE",9.f},
    {Team::side_Republic,"rep_fly_gunship","LAAT/i",6.f},
    {Team::side_Republic,"rep_fly_gunship_sc","LAAT/i transport",6.f},
    {Team::side_Republic,"rep_fly_arc170fighter_sc","ARC-170",6.f},
    {Team::side_Republic,"rep_fly_vwing","V-wing",6.f},
    {Team::side_Republic,"rep_fly_jedifighter_sc","Jedi starfighter",6.f},
    {Team::side_Republic,"rep_fly_anakinstarfighter_sc","Anakin fighter",6.f},
    {Team::side_CIS,"cis_hover_aat","AAT",4.f},
    {Team::side_CIS,"cis_hover_stap","STAP",4.f},
    {Team::side_CIS,"cis_tread_hailfire","Hailfire",4.f},
    {Team::side_CIS,"cis_tread_snailtank","Tank droid",4.f},
    {Team::side_CIS,"cis_walk_spider","Spider droid",4.f},
    {Team::side_CIS,"cis_walk_spiderkas","Spider (Kashyyyk)",4.f},
    {Team::side_CIS,"cis_fly_droidfighter_sc","Vulture",6.f},
    {Team::side_CIS,"cis_fly_tridroidfighter","Tri-fighter",6.f},
    {Team::side_CIS,"cis_fly_greviousfighter","Belbullab",6.f},
    {Team::side_CIS,"cis_fly_maf","MAF",6.f},
    {Team::side_CIS,"cis_fly_droidgunship","Droid gunship",6.f},
    {Team::side_Empire,"imp_hover_fightertank","TX-130T",4.f},
    {Team::side_Empire,"imp_hover_speederbike","Speeder bike",4.f},
    {Team::side_Empire,"imp_walk_atst","AT-ST",4.f},
    {Team::side_Empire,"imp_walk_atat","AT-AT",10.f},
    {Team::side_Empire,"imp_walk_atst_jungle","AT-ST jungle",4.f},
    {Team::side_Empire,"imp_walk_atst_snow","AT-ST snow",4.f},
    {Team::side_Empire,"imp_fly_tiefighter_sc","TIE fighter",6.f},
    {Team::side_Empire,"imp_fly_tiebomber_sc","TIE bomber",6.f},
    {Team::side_Empire,"imp_fly_tieinterceptor","TIE interceptor",6.f},
    {Team::side_Empire,"imp_fly_trooptrans","Shuttle",6.f},
    {Team::side_Alliance,"all_hover_combatspeeder","Combat speeder",4.f},
    {Team::side_Alliance,"all_hover_bos_combatspeeder","Bothan speeder",4.f},
    {Team::side_Alliance,"all_walk_tauntaun","Tauntaun",4.f},
    {Team::side_Alliance,"all_fly_snowspeeder","Snowspeeder",6.f},
    {Team::side_Alliance,"all_fly_xwing_sc","X-wing",6.f},
    {Team::side_Alliance,"all_fly_ywing_sc","Y-wing",6.f},
    {Team::side_Alliance,"all_fly_awing","A-wing",6.f},
    {Team::side_Alliance,"all_fly_gunship_sc","Transport",6.f},
};

static bool loaded(const Model& m)
{
    auto* cls=EntityClass::Find(PblHash(m.name));
    if (!cls || !(cls->IsRtti(EntityHoverClass::rttiHashEntityHoverClass) ||
                   cls->IsRtti(EntityWalkerClass::rttiHashEntityWalkerClass) ||
                   cls->IsRtti(EntityFlyerClass::rttiHashEntityFlyerClass))) return false;
    // Some retail classes (e.g. Jedi fighter) exist without geometry. Build dereferences both pointers.
    auto* model=static_cast<EntityGeometryClass*>(cls)->mModel;
    return model && model->_mModel;
}

void VehiclePools()
{
    if (NetGame::IsEnabled()) return;
    for (auto& h:fleet) h=nullptr;
    serial=0;
    for (int team=1;team<=2;team++)
    {
        auto* t=Team::GetPtr(team);
        if (!t) continue;
        const char* names[sizeof(models)/sizeof(Model)]={};
        unsigned hashes[sizeof(models)/sizeof(Model)]={};
        unsigned count=0;
        for (const auto& m:models)
        {
            if (t->GetSide()!=m.side || EntityClass::Find(PblHash(m.name))) continue;
            names[count]=m.name;
            hashes[count++]=PblHash(m.name);
        }
        if (count)
        {
            char path[24];
            snprintf(path,sizeof(path),"SIDE\\%.3s.lvl",names[0]);
            LoadUtil::ReadDataFile(path,nullptr,0,hashes,count,names);
        }
    }
    // Reserve the worst-case three leg pairs and four blends per walker.
    const struct { const char* name; int count; } pools[]={
        {"EntityHover",1},{"EntityWalker",1},{"CommandWalker",1},{"EntityFlyer",1},
        {"CommandFlyer",1},{"WalkerLegPair",3},{"WalkerBlend",4},{"WalkerBlendUnit",12},
        {"MountedTurret",6},{"PassengerSlot",10},{"Aimer",8}
    };
    for (auto& entry:pools)
        if (auto* pool=MemoryPool::Find(entry.name))
            pool->SetCount(pool->GetCount()+fleetLimit*entry.count);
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

static const Model* modelFor(int team,int index)
{
    auto* t=Team::GetPtr(team);
    if (!t) return nullptr;
    for (const auto& m:models)
        if (m.side==t->GetSide() && loaded(m) && index--==0) return &m;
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
static bool folded=true, vehiclesOnly;
static int vehiclePage;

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

static bool allowedDrop(PblVector3 p,bool armor,float radius=4.f)
{
    if (!clearSite(p,armor?radius:.8f)) return false;
    for(int i=0;i<4;++i)
    {
        auto q=slot(p,i,armor?radius:1.6f);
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
    heldKeys=0; until=0; catalogueTeam=0; folded=true; vehiclesOnly=false; vehiclePage=page=0;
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
    if (!model || !loaded(*model) || !fleetFree() || !allowedDrop(armorDrop,true,model->radius))
    { vehicle.cancel(); notify("Vehicle site unavailable"); return; }
    if (!available(team,true) || EntitySoldier::sMemoryPool.IsFull())
    { vehicle.cancel(); notify("No driver available"); return; }
    auto* cls=EntityClass::Find(PblHash(model->name));
    EntityDesc desc;
    desc.mMatrix.SetTranslation(armorDrop);
    char name[40];
    do {
        snprintf(name,sizeof(name),"commander_vehicle_%u",++serial);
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
        if (obj->IsRtti(EntityFlyer::rttiHashEntityFlyer)) notify("Aircraft deployed - AI pilot");
        else { newVehicle=obj->GetHandleId(); notify("Driver ready"); }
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
#ifdef BF2_COMMANDER_SMOKE
    char batch[12]={};
    const DWORD length=GetEnvironmentVariableA("BF2_RTS_FLEET_BATCH",batch,sizeof(batch));
    if (length && length<sizeof(batch) && atoi(batch)>=0 && atoi(batch)<16)
    {
        static int frame=0;
        const int team=localTeam();
        if (frame==24 && team) for (const auto& m:models) if (m.side==Team::GetPtr(team)->GetSide()) LOG(LogRender,Inform,"Roster %s loaded=%d",m.name,loaded(m));
        if (team && ++frame>=25 && frame<=85 && (frame-25)%20==0)
        {
            int index=atoi(batch)+(frame-25)/20;
            if (const auto* m=modelFor(team,index))
            {
                LOG(LogRender,Inform,"Test build %d %s",index,m->name);
                for(int i=0;i<625;i++)
                {
                    int j=(i*47+index*101)%625;
                    PblVector3 p(float(j%25-12)*16,0,float(j/25-12)*16);
                    p.y=Ground(p.x,p.z);
                    if (!allowedDrop(p,true,m->radius)) continue;
                    armorDrop=p;
                    vehicle.begin(team,1,GameLoop::GetMissionTime(),index);
                    break;
                }
            }
        }
    }
#endif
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
