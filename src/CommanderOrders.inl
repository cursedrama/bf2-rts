// Included inside namespace Commander after Ground().
struct Order
{
    bool active=false, pending=false;
    unsigned id=0;
    int team=0;
    PblVector3 goal;
    float deadline=0, lastProgress=0, best=0;
    bool retried=false;
    PblHandle<GameObject> target;
    bool focus=false, visible=false, holding=false;
    float repath=0;
    PblVector3 lastGoal;
#ifdef BF2_COMMANDER_SMOKE
    float lastShot=0;
#endif
};
static Order orders[32];
static int activeOrders;
static Selection selected;
static Point cursor, anchor;
static bool dragging;
static unsigned lastButtons;
static float feedbackUntil;
static bool rejected;

static Controllable* friendly(Character* who, Character* local)
{
    if (!who || !local || who==local || who->GetTeamNumber()!=local->GetTeamNumber() ||
        who->IsPlayer() || who->mRemote || !who->mUnit) return nullptr;
    if (auto* seat=who->mVehicle)
    {
        auto* obj=seat->GetGameObject();
        if (!obj || !obj->IsAlive() || obj->GetControllable()!=seat ||
            seat->GetPilot()!=who->mUnit || obj->GetTeam()!=local->GetTeamNumber() ||
            !(obj->IsRtti(EntityHover::rttiHashEntityHover) || obj->IsRtti(EntityWalker::rttiHashEntityWalker)) || !UnitControllerPtr(seat)) return nullptr;
        return seat;
    }
    auto* unit=who->mUnit;
    if (!unit->GetGameObject() || !unit->GetGameObject()->IsAlive() ||
        !unit->GetEntity() || !unit->GetEntity()->IsRtti(EntitySoldier::rttiHashEntitySoldier) ||
        !UnitControllerPtr(unit)) return nullptr;
    return unit;
}

static unsigned identity(Controllable* unit) { return unit->GetGameObject()->GetHandleId(); }

static Order* lookup(unsigned id)
{
    for (auto& o:orders) if (o.active && o.id==id) return &o;
    return nullptr;
}

static bool targetable(GameObject* obj)
{
    if (!obj || !obj->IsAlive()) return false;
    if (obj->IsRtti(EntitySoldier::rttiHashEntitySoldier))
    {
        auto* unit=obj->GetControllable();
        auto* c=unit?unit->GetCharacter():nullptr;
        return c && !c->mVehicle && !c->mRemote && c->mUnit==unit;
    }
    return AIUtil::IsVehicle(obj);
}

static bool hostile(GameObject* obj,GameObject* observer)
{
    return targetable(obj) && observer->IsMyEnemy(obj);
}

static PblVector3 aimPoint(GameObject* obj)
{
    return obj->IsRtti(EntitySoldier::rttiHashEntitySoldier)?
        obj->GetMatrix()[3]+PblVector3(0,1,0):obj->GetCollisionCenter();
}

struct Pick
{
    GameObject* object=nullptr;
    PblVector3 point=PblVector3(0,0,0);
    bool surface=false;
    int kind=0;
};

static Pick cast(const PblVector3& start,const PblVector3& end,int filter=0)
{
    Pick result;
    CollisionObject* body=nullptr;
    PblVector3 normal(0,0,0);
    const float t=CollisionManager::RayHit(start,end,body,&normal,nullptr,0,filter,false);
    if (!body || !(t>=0 && t<1)) return result;
    result.point=start+(end-start)*t;
    result.kind=body->GetCollisionType();
    result.object=body->GetGameObject();
    if (body->mParent && body->mParent->GetGameObject() && AIUtil::IsVehicle(body->mParent->GetGameObject()))
        result.object=body->mParent->GetGameObject();
    result.surface=(result.kind==COLL_TERRAIN || result.kind==COLL_STATIC) && normal.y>=.65f &&
        !targetable(result.object);
    if (result.surface)
    {
        float water;
        if ((BoundaryManager::Instance() && BoundaryManager::Instance()->IsOutOfBounds(result.point)) ||
            (RedWater::GetWaterHeight(result.point,water) && water>result.point.y+.25f))
            result.surface=false;
    }
    return result;
}

static Pick pickAt(RedCamera* camera,Point pixel,float w,float h)
{
    const auto& v=camera->GetMatrix();
    const auto dir=v[0]*((2*pixel.x/w-1)*camera->_fTanHalfFOVWidth)
                  +v[1]*((1-2*pixel.y/h)*camera->_fTanHalfFOVHeight)-v[2];
    return cast(v[3],v[3]+dir*600.f);
}

static PblVector3 surfaceSlot(const PblVector3& center,Point pos)
{
    if (!pos.x && !pos.y) return center;
    // Keep offsets on the clicked level, contracting the formation near ledges.
    for(float scale=1;scale>=.25f;scale*=.5f)
    {
        auto probe=center+PblVector3(pos.x*scale,0,pos.y*scale);
        auto hit=cast(probe+PblVector3(0,1.5f,0),probe-PblVector3(0,1.5f,0),COLL_STATIC|COLL_TERRAIN);
        if (hit.surface) return hit.point;
    }
    return center;
}

// Run once per high-level threat update. Combat must not replace the navigator.
void Attack(UnitController* bot)
{
    auto* order=lookup(identity(bot->GetMe()));
    if (order && order->focus)
    {
        auto& low=bot->GetLowLevel();
        GameObject* target=order->target;
        PblVector3 point;
        order->visible=hostile(target,bot->GetMe()->GetGameObject()) &&
                       AIUtil::CanSee(bot->GetMe(),target,&point);
        if (!order->visible)
        {
            low.SetFireRequest(false,false);
            low.SetTarget(nullptr);
            low.SetHeadingDefault();
            return;
        }
        if (bot->mAgent)
        {
            auto& attack=bot->mAgent->mAttackHelper;
            attack.SetVisibleTarget(target);
            attack.SelectBestWeapon();
        }
        low.SetTarget(target);
        low.SetHeading(target);
        low.SetFireRequest(false,true);
        return;
    }
    if (bot->mAgent)
    {
        bot->mAgent->mAttackHelper.Update();
        bot->mAgent->FaceTarget();
        return;
    }
    // An immediate order can arrive before the controller enters its first state.
    auto& low=bot->GetLowLevel();
    auto* enemy=bot->mThreatManager.GetVisibleObject();
    if (enemy && (!enemy->IsAlive() || !bot->GetMe()->GetGameObject()->IsMyEnemy(enemy))) enemy=nullptr;
    low.SetTarget(enemy);
    if (enemy) low.SetHeading(enemy);
    else low.SetHeadingDefault();
    low.SetFireRequest(false,enemy!=nullptr);
}

// The controller calls this in place of its autonomous decision for this update.
// Leave path following and avoidance to BF2's normal low-level update.
bool Move(UnitController* bot)
{
    if (!activeOrders || NetGame::IsEnabled() || !bot->GetMe() || !bot->GetMe()->GetGameObject()) return false;
    auto* unit=bot->GetMe();
    // Turret and passenger controllers can share the hull's object handle.
    if (unit->GetGameObject()->GetControllable()!=unit) return false;
    auto* o=lookup(identity(unit));
    if (!o) return false;
    auto* player=NetGame::GetLocalPlayer(0);
    GameObject* target=o->target;
    const bool lost=o->focus && !hostile(target,unit->GetGameObject());
    if (o->focus && !lost) o->goal=aimPoint(target);
    const PblVector3 delta=o->goal-unit->GetMatrix().GetTranslation();
    const float d2=delta.x*delta.x+delta.z*delta.z;
    const float now=GameLoop::GetMissionTime();
    const float distance=sqrtf(d2);
    if (o->pending || distance<o->best-.5f)
    {
        o->best=distance;
        o->lastProgress=now;
    }
    const bool armor=unit->GetGameObject()->IsRtti(EntityHover::rttiHashEntityHover) || unit->GetGameObject()->IsRtti(EntityWalker::rttiHashEntityWalker);
    const bool commanderUnit=Extra(unit->GetCharacter());
    const float range=armor?45.f:25.f;
    const bool hold=o->focus && !lost && o->visible && distance<range+(o->holding?5.f:0.f);
    if (o->focus && !lost && hold!=o->holding)
    {
        o->holding=hold;
        o->pending=!hold;
        o->retried=false;
        o->lastProgress=now;
        if (hold) bot->GetLowLevel().SetNavigator_Stationary();
    }
    const bool stalled=!hold &&now-o->lastProgress>(commanderUnit && !o->retried ? 1.f : 4.f);
    if (friendly(unit->GetCharacter(),player)!=unit || player->GetTeamNumber()!=o->team ||
        lost || now>=o->deadline || (!o->focus && d2<=(armor?12.25f:2.25f)) || (stalled && o->retried))
    {
        LOG(LogRender, Inform, "Commander: order ended id=%u remaining=%.2f", o->id, sqrtf(d2));
        if (o->focus) LOG(LogRender,Inform,"C3.6 end id=%u lost=%d",o->id,lost);
        o->active=false;
        --activeOrders;
        bot->GetLowLevel().SetFireRequest(false,false);
        bot->GetLowLevel().SetTarget(nullptr);
        bot->GetLowLevel().SetHeadingDefault();
        bot->GetLowLevel().SetNavigator_Stationary();
        return false;
    }
#ifdef BF2_COMMANDER_SMOKE
    auto* weapon=unit->GetCurWpn();
    if (NetGame::GetTurnNumber()%30==0)
        LOG(LogRender,Inform,"C3.5 sight id=%u agent=%d target=%d",o->id,bot->mAgent!=nullptr,bot->mThreatManager.GetVisibleObject()!=nullptr);
    if (weapon && weapon->mLastFireTime>o->lastShot)
    {
        o->lastShot=weapon->mLastFireTime;
        if (o->focus && bot->GetLowLevel().GetTarget()==target)
            LOG(LogRender,Inform,"C3.6 shot id=%u target=%u",o->id,target->GetHandleId());
        LOG(LogRender,Inform,"C3.5 shot %s id=%u remaining=%.2f",armor?"tank":"soldier",o->id,distance);
    }
    if (NetGame::GetTurnNumber()%30==0) LOG(LogRender, Inform, "Commander: progress id=%u distance=%.2f",o->id,sqrtf(d2));
#endif
    if (o->focus && !hold && !o->pending && now>=o->repath)
    {
        const auto drift=o->lastGoal-o->goal;
        if (drift.x*drift.x+drift.z*drift.z>16.f) o->pending=true;
    }
    if (stalled)
    {
        o->retried=true;
        o->pending=true;
        o->lastProgress=now;
        LOG(LogRender, Inform, "Commander: retry path id=%u",o->id);
    }
    if (armor) bot->GetLowLevel().mExitVehicle=false;
    if (o->pending)
    {
        o->lastGoal=o->goal;
        o->repath=now+.6f;
        auto destination=o->goal;
        if (o->focus)
        {
            auto floor=cast(destination+PblVector3(0,.2f,0),destination-PblVector3(0,600,0),COLL_STATIC|COLL_TERRAIN);
            if (floor.surface) destination=floor.point;
        }
        if (armor ? !o->retried : (o->retried && commanderUnit))
            bot->GetLowLevel().SetNavigator_GotoDirect(destination,false,false);
        else bot->GetLowLevel().SetNavigator_Goto(destination,nullptr,false,false);
        o->pending=false;
        LOG(LogRender, Inform, "Commander: path id=%u distance=%.2f",o->id,sqrtf(d2));
    }
    return true;
}

static bool issue(PblVector3 hit, int team,GameObject* target=nullptr)
{
    const float now=GameLoop::GetMissionTime();
    int available=0;
    for (auto& o:orders)
    {
        if (o.active && o.deadline<=now) { o.active=false; --activeOrders; }
        if (!o.active || selected.find(o.id)>=0) ++available;
    }
    if (!selected.count || available<selected.count) return false;
    bool vehicles[Selection::capacity]{};
    int tanks=0, foot=0, armor=0;
    auto* player=NetGame::GetLocalPlayer(0);
    for(int i=0;i<Character::sCharacterLimit;++i)
    {
        auto* c=Character::GetPtr(i);
        if (!c->mVehicle) continue;
        if (auto* u=friendly(c,player))
        {
            int k=selected.find(identity(u));
            if (k>=0) { vehicles[k]=true; ++tanks; }
        }
    }
    for (int i=0;i<selected.count;i++)
    {
        Order* o=lookup(selected.ids[i]);
        if (!o) for (auto& slot:orders) if (!slot.active) {o=&slot; break;}
        if (!o) return false;
        const auto pos=vehicles[i]?formation(true,armor++,tanks,selected.count-tanks):
                                    formation(false,foot++,tanks,selected.count-tanks);
        o->goal=target?hit:surfaceSlot(hit,pos);
#ifdef BF2_COMMANDER_SMOKE
        if (o->active && o->focus && !target) LOG(LogRender,Inform,"C3.6 terrain override id=%u",o->id);
#endif
        o->target=target;
        o->focus=target!=nullptr;
        o->visible=o->holding=false;
        o->team=team;
        o->id=selected.ids[i];
        if (!o->active) ++activeOrders;
        o->active=o->pending=true;
#ifdef BF2_COMMANDER_SMOKE
        o->lastShot=now;
#endif
        o->deadline=now+45;
        o->retried=false;
    }
    if (target) LOG(LogRender,Inform,"C3.6 attack count=%d target=%u vehicle=%d",selected.count,target->GetHandleId(),AIUtil::IsVehicle(target));
    else LOG(LogRender, Inform, "Commander: move %d to %.1f %.1f",selected.count,hit.x,hit.z);
    return true;
}

struct Overlay
{
    RedScreenGroupElement group;
    RedVectorElement lines;
    Overlay()
    {
        group.SetZOrder(0);
        group.Enable(true);
        group.AddElement(&lines);
        lines.Enable(true);
        group.AddToRedScreen();
    }
    ~Overlay()
    {
        group.RemoveFromRedScreen();
        group.RemoveElement(&lines);
    }
    void color(unsigned char r,unsigned char g,unsigned char b)
    {
        auto& c=lines.m_curPoint.color;
        c.r=r; c.g=g; c.b=b; c.a=255;
    }
    void box(Point a, Point b)
    {
        lines.MovePen(a.x,a.y);
        lines.DrawLine(b.x,a.y); lines.DrawLine(b.x,b.y);
        lines.DrawLine(a.x,b.y); lines.DrawLine(a.x,a.y);
    }
    void marker(Point p,float radius)
    {
        box({p.x-radius,p.y-radius},{p.x+radius,p.y+radius});
    }
};
static Overlay *hud,*hostiles;



static bool project(RedCamera* camera, const PblVector3& point, float w, float h, Point& pixel)
{
    const auto& view=camera->GetMatrix();
    const auto v=point-view[3];
    const auto& back=view[2];
    if (v.x*back.x+v.y*back.y+v.z*back.z>=-0.1f) return false;
    const auto p=camera->TransformWorldPointToProjectionSpace(point);
    pixel={(1+p.x)*w*.5f,(1+p.y)*h*.5f};
    return pixel.inside({0,0},{w,h});
}

static bool terrain(RedCamera* camera,float w,float h,PblVector3& hit)
{
    const auto& view=camera->GetMatrix();
    const auto dir=view[0]*((2*cursor.x/w-1)*camera->_fTanHalfFOVWidth)
                 + view[1]*((1-2*cursor.y/h)*camera->_fTanHalfFOVHeight)-view[2];
    if (dir.y>=-0.01f) return false;
    const auto span=dir*600.f;
    const float t=RedTerrain::RayHit(view[3],view[3]+span,.1f,3.f);
    if (!(t>0 && t<1)) return false;
    hit=view[3]+span*t;
    const float limit=(RedTerrain::_iPointsPerDimension-2)*RedTerrain::_fMetersPerPoint;
    const float x=hit.x+RedTerrain::_fTerrainCenterX,z=hit.z+RedTerrain::_fTerrainCenterZ;
    return x>0 && z>0 && x<limit && z<limit;
}
#include "CommanderPanel.inl"

static void closeOverlay()
{
    Supply::placing=0; Supply::autoSelect=false;
    delete panel; panel=nullptr; consumedClick=false;
    delete hostiles; hostiles=nullptr;
    delete hud;
    hud=nullptr;
    dragging=false;
    selected.count=0;
    feedbackUntil=0;
}

static void interact(RedCamera* camera, Character* player, RedMouse* mouse, RedKeyboard* keys, int testStep)
{
    const float w=float(RedInterfaceScreen::GetScreenWidth()), h=float(RedInterfaceScreen::GetScreenHeight());
    if (w<1 || h<1) return;
    unsigned buttons=mouse->m_uiDownButtons & 7;
    if (!hud)
    {
        hostiles=new Overlay;
        hud=new Overlay;
        cursor={w/2,h/2};
        lastButtons=buttons;
    }
    if (!panel) panel=new SupplyPanel;
    if (!(buttons&4) || panel->overHud || (panel->captured&4))
    {
        cursor.x=Clamp(cursor.x+mouse->m_dX,0.f,w-1);
        cursor.y=Clamp(cursor.y+mouse->m_dY,0.f,h-1);
    }
    struct Enemy { GameObject* obj; Point pixel; bool vehicle; };
    Enemy enemies[96];
    int count=0;
    GameObject* objects[600];
    const int found=TeamManager::sGetObjectsInRange(camera->GetMatrix()[3],600.f,objects,600,player->GetTeamPtr(),1,nullptr);
    for(int i=0;i<found && count<96;++i)
    {
        auto* obj=objects[i];
        Point p;
        if (targetable(obj) && project(camera,aimPoint(obj),w,h,p))
            enemies[count++]={obj,p,AIUtil::IsVehicle(obj)};
    }
    struct Candidate { unsigned id; Point pixel; bool armor; GameObject* obj; };
    Candidate shown[96];
    int n=0;
    bool valid[Selection::capacity]{};
    for (int i=0;i<Character::sCharacterLimit;++i)
    {
        auto* unit=friendly(Character::GetPtr(i),player);
        if (!unit) continue;
        const unsigned id=identity(unit);
        const int slot=selected.find(id);
        if (slot>=0) valid[slot]=true;
        Point p;
        if (n<96 && project(camera,aimPoint(unit->GetGameObject()),w,h,p))
            shown[n++]={id,p,Character::GetPtr(i)->mVehicle!=nullptr,unit->GetGameObject()};
    }
    for (int i=selected.count-1;i>=0;--i) if (!valid[i]) selected.remove(i);
#ifdef BF2_COMMANDER_SMOKE
    buttons=0;
    if (testStep>=40 && testStep<=58)
    {
        const float dp=UiSystem::FrameScale();
        cursor={dp*75,dp*72};
        if (testStep>=44 && testStep<=47) cursor.x=dp*173;
        if (testStep>=48 && testStep<=49) cursor.x=dp*365;
        if (testStep>=50 && testStep<=51) cursor.x=dp*264;
        if (testStep>=52 && testStep<=53) cursor.x=dp*365;
        if (testStep==55 || testStep==56) cursor={w*.5f,h*.5f};
        if (testStep<=54 && !(testStep%2)) buttons=1;
        if (testStep==55) buttons=1;
        if (testStep==57) buttons=2;
    }
    // Open the initially collapsed catalogue before testing class and vehicle picks.
    if (testStep==62 || testStep==63)
    {
        const float dp=UiSystem::FrameScale();
        cursor=panel->status?Point{75*dp,72*dp}:Point{w/2+250,h-175};
        buttons=testStep==62?1:0;
    }
    if (testStep>=160 && testStep<=164)
    {
        float dp=UiSystem::FrameScale();
        cursor={dp*75,dp*36};
        if (testStep==160) buttons=2;
        if (testStep==162) buttons=1;
        if (testStep==163) cursor={w*.5f,h*.5f};
        if (testStep==164) LOG(LogRender,Inform,"C4.2 after capture selected=%d",selected.count);
    }
    if (testStep>=166 && testStep<=170)
    {
        float dp=UiSystem::FrameScale();
        cursor={w*.5f-270*dp,h-90*dp};
        if (testStep==166) buttons=2;
        if (testStep==168) buttons=1;
        if (testStep==169) cursor={w*.5f,h*.5f};
        if (testStep==170) LOG(LogRender,Inform,"C4.3 after dock capture selected=%d",selected.count);
    }
    const bool moreArmor=testStep>=280 && testStep<=342 && (testStep-280)%30<=2;
    const bool moreTroops=testStep>=370 && testStep<=402 && (testStep-370)%30<=2;
    const bool armorTest=testStep==100 || testStep==102 || moreArmor;
    if (((testStep>=68 && testStep<=69) || (testStep>=86 && testStep<=87) || (testStep>=90 && testStep<=91) || (testStep>=114 && testStep<=115)) && panel->status)
    {
        const float dp=UiSystem::FrameScale();
        cursor={w/2+(testStep<70?155.f:testStep>=114?-42.f:330.f)*dp,h-205*dp};
        if (!(testStep%2)) buttons=1;
    }
    if (testStep==100 || testStep==130 || ((moreArmor || moreTroops) && testStep%10==0))
    { cursor={w/2+(armorTest?24.f:-120.f),h-108}; buttons=1; }
    if (testStep==100 && modelFor(player->GetTeamNumber(),1)) cursor={w/2+155,h-176};
    if (testStep==130) cursor={w/2,h-241};
    if (panel->status && (buttons&1) && (testStep==100 || testStep==130 || moreArmor || moreTroops))
    {
        const float dp=UiSystem::FrameScale();
        cursor={w*.5f+(armorTest?110.f:10.f)*dp,h-40*dp};
        if (testStep==100) cursor={w*.5f+280*dp,h-173*dp};
        if (testStep==130) cursor={w*.5f+111*dp,h-173*dp};
    }
    if (testStep==102 || testStep==132 || ((moreArmor || moreTroops) && testStep%10==2))
    {
        for(int y=2;y<=7;++y)
        {
            for(int x=2;x<=8;++x)
            {
                cursor={w*x*.1f,h*y*.1f};
                PblVector3 p;
                if (terrain(camera,w,h,p) && Supply::allowedDrop(p,armorTest))
                { buttons=1; break; }
            }
            if (buttons) break;
        }
    }
    if (testStep==142 || testStep==143)
        for (int i=0;i<n;++i) if (shown[i].armor && (GameObject*)fleet[0] &&
            shown[i].id==fleet[0]->GetHandleId())
        { cursor=shown[i].pixel; buttons=testStep==142?1:0; }
    if (testStep==270 && !_stricmp(GameLoop::mMissionScript,"geo1c_con"))
    {
        cursor={w*.56f,h*.6f};
        buttons=2;
    }
    if (testStep==202 || testStep==212 || testStep==222)
    {
        bool clicked=false;
        for(int y=2;y<=7 && !clicked;++y) for(int x=2;x<=8;++x)
        {
            Point p={w*x*.1f,h*y*.1f};
            auto sample=pickAt(camera,p,w,h);
            if ((testStep==202 && sample.kind==COLL_STATIC && sample.surface && sample.point.y>Ground(sample.point.x,sample.point.z)+2) ||
                (testStep==212 && sample.kind==COLL_STATIC && !sample.surface) ||
                (testStep==222 && sample.kind==COLL_TERRAIN && sample.surface))
            { cursor=p; buttons=2; clicked=true; break; }
        }
    }
    if (testStep==410 || testStep==411 || testStep==470 || testStep==471)
    {
        for(int i=0;i<n;++i)
        {
            if (shown[i].armor || shown[i].pixel.y>=h-160 ||
                pickAt(camera,shown[i].pixel,w,h).object!=shown[i].obj) continue;
            cursor=shown[i].pixel;
            buttons=(testStep==410 || testStep==470)?1:0;
            break;
        }
    }
    if (testStep==420) { cursor={1,1}; buttons=1; }
    if (testStep==421) cursor={w-1,h-160};
    if (testStep==465)
    {
        int crew=0;
        for(auto& h:fleet)
        {
            GameObject* obj=h;
            if (obj && obj->IsAlive() && obj->GetControllable()->GetPilot()) ++crew;
        }
        LOG(LogRender,Inform,"C3.4 crewed=%d available infantry=%d",crew,available(player->GetTeamNumber()));
    }
    if (testStep==150 || testStep==250)
    {
        for(int i=0;i<count;++i)
            if (enemies[i].vehicle==(testStep==250) && enemies[i].pixel.y<h-160 &&
                pickAt(camera,enemies[i].pixel,w,h).object==enemies[i].obj)
            { cursor=enemies[i].pixel; buttons=2; break; }
    }
#endif
    unsigned press=buttons&~lastButtons;
    unsigned release=lastButtons&~buttons;
    lastButtons=buttons;
    bool blocked=false;
    const unsigned clicked=panel->pointer(w,h,press,release,blocked);
    const Pick ray=blocked?Pick{}:pickAt(camera,cursor,w,h);
    GameObject* pickedObject=ray.object;
    // A small tolerance for distant units only applies over open terrain.
    // A second ray must actually reach the candidate before accepting it.
    if (!blocked && ray.kind==COLL_TERRAIN && !Supply::placing && (!dragging || anchor.squared(cursor)<=36))
    {
        float best=25.f;
        auto snap=[&](Point pixel,GameObject* candidate)
        {
            const float d=pixel.squared(cursor);
            if (d<best && pickAt(camera,pixel,w,h).object==candidate)
            { pickedObject=candidate; best=d; }
        };
        for(int i=0;i<n;i++) snap(shown[i].pixel,shown[i].obj);
        for(int i=0;i<count;i++) snap(enemies[i].pixel,enemies[i].obj);
    }
    auto* control=targetable(pickedObject)?pickedObject->GetControllable():nullptr;
    const bool selectable=control && friendly(control->GetCharacter(),player)==control;
    const bool attackable=targetable(pickedObject) &&
        player->GetTeamPtr()->GetAffiliation(pickedObject->GetTeam())<0 &&
        player->GetTeamPtr()->GetAffiliation(pickedObject->GetPerceivedTeam())<0;
    if (supplyInput(camera,player,keys,w,h,press,release,testStep,targetable(pickedObject),blocked,clicked)) { press=release=0; dragging=false; }
    if (press&1) { anchor=cursor; dragging=true; }
    int nearest=-1;
    for(int i=0;i<n;i++) if (pickedObject==shown[i].obj) nearest=i;
#ifdef BF2_COMMANDER_SMOKE
    if (press || release) LOG(LogRender,Inform,"C3.8 ray kind=%d surface=%d direct=%u picked=%u",ray.kind,ray.surface,
        ray.object?ray.object->GetHandleId():0,pickedObject?pickedObject->GetHandleId():0);
#endif
    if ((release&1) && dragging)
    {
        bool shift=keys->IsKeyDown(DIK_LSHIFT)||keys->IsKeyDown(DIK_RSHIFT);
#ifdef BF2_COMMANDER_SMOKE
        shift=shift || testStep==143;
#endif
        if (!shift) selected.count=0;
        if (anchor.squared(cursor)>36)
        {
            for (int i=0;i<n;i++) if (shown[i].pixel.inside(anchor,cursor) &&
                pickAt(camera,shown[i].pixel,w,h).object==shown[i].obj) selected.add(shown[i].id);
        }
        else if (selectable) selected.add(pickedObject->GetHandleId(),shift);
        LOG(LogRender, Inform, "Commander: selected %d",selected.count);
        dragging=false;
    }
    const float now=GameLoop::GetMissionTime();
    int hovered=-1;
    hostiles->group.Enable(!Supply::placing);
    hostiles->lines.Begin();
    for(int i=0;i<count;++i) if (pickedObject==enemies[i].obj) hovered=i;
    for(int i=0;i<count;++i)
    {
        const auto& e=enemies[i];
        if (i!=hovered && pickAt(camera,e.pixel,w,h).object!=e.obj) continue;
        hostiles->color(255,i==hovered?180:65,65);
        hostiles->marker(e.pixel,(e.vehicle?14.f:5.f)+(i==hovered?5.f:0.f));
    }
    hostiles->lines.End();
    if ((press&2) && !dragging)
    {
        if (attackable)
        {
            auto* target=pickedObject;
            rejected=!issue(aimPoint(target),player->GetTeamNumber(),target);
            if (!rejected) Supply::notify(AIUtil::IsVehicle(target)?"Attack vehicle":"Attack infantry");
        }
        else rejected=!selected.count || !ray.surface || targetable(pickedObject) || !issue(ray.point,player->GetTeamNumber());
#ifdef BF2_COMMANDER_SMOKE
        LOG(LogRender,Inform,"C3.8 command rejected=%d hitY=%.1f",rejected,ray.point.y);
#endif
        feedbackUntil=now+.45f;
    }
    if (panel->status)
    {
        const int team=player->GetTeamNumber();
        const int freeHull=fleetFree(),freeCrew=available(team,true);
        panel->updateStatus(Supply::factionName(player->GetTeamPtr()->GetSide()),selected.count,available(team),
            modelFor(team,0)?(freeHull<freeCrew?freeHull:freeCrew):0);
        panel->selection(player);
    }
    auto& ui=*hud;
    ui.group.Enable(true);
    ui.lines.Begin();
    // Each separate path adds two transparent bridge vertices. At most 96 markers
    // plus twelve routes, a rectangle and cursor, within RedVectorElement's 1024.
    for (int i=0;i<n;i++)
    {
        const auto& item=shown[i];
        if (i!=nearest && pickAt(camera,item.pixel,w,h).object!=item.obj) continue;
        const bool picked=selected.find(item.id)>=0;
        if (picked) ui.color(80,255,110);
        else if (i==nearest) ui.color(255,234,96);
        else if (item.armor) ui.color(255,155,60);
        else ui.color(100,210,255);
        ui.marker(item.pixel,item.armor?(picked?18.f:14.f):picked?10.f:i==nearest?8.f:4.f);
        auto* o=picked?lookup(item.id):nullptr;
        Point dest;
        if (o && project(camera,o->goal,w,h,dest))
        {
            if (o->focus) ui.color(255,65,65); else ui.color(255,202,60);
            ui.lines.MovePen(item.pixel.x,item.pixel.y);
            ui.lines.DrawLine(dest.x,dest.y);
            ui.marker(dest,5);
        }
    }
    if (!Supply::placing) drawPosts(ui,camera,player->GetTeamNumber(),w,h);
    else if (!blocked)
    {
        using namespace Supply;
        if (validDrop) ui.color(65,255,135);
        else ui.color(255,70,65);
        PblVector3 target;
        if (terrain(camera,w,h,target))
        {
            Point p[4];
            bool visible=true;
            for(int i=0;i<4;i++)
            {
                const auto* model=modelFor(player->GetTeamNumber(),vehicleChoice);
                const auto pos=slot(target,i,placing==2 && model?model->radius:1.6f);
                if (!project(camera,pos,w,h,p[i])) { visible=false; continue; }
                if (placing==1) { ui.marker(p[i],5); ui.lines.MovePen(p[i].x,p[i].y-5); ui.lines.DrawLine(p[i].x,p[i].y-12); }
            }
            if (visible && placing==2)
            {
                ui.lines.MovePen(p[0].x,p[0].y);
                for(int i : {1,3,2,0}) ui.lines.DrawLine(p[i].x,p[i].y);
            }
        }
        ui.marker(cursor,13);
    }
    if (dragging) { ui.color(85,250,165); ui.box(anchor,cursor); }
    for (int pass=0; !panel->overHud && pass<3; ++pass)
    {
        if (pass<2) ui.color(8,17,30);
        else if (feedbackUntil>now && rejected) ui.color(255,70,60);
        else if (feedbackUntil>now) ui.color(95,255,140);
        else ui.color(255,255,255);
        const float x=cursor.x+(pass==0?-1:pass==1?1:0),y=cursor.y;
        ui.lines.MovePen(x,y); ui.lines.DrawLine(x+2,y+23);
        ui.lines.DrawLine(x+8,y+16); ui.lines.DrawLine(x+20,y+16); ui.lines.DrawLine(x,y);
        if (pass==2)
        {
            for (int i=2;i<16;++i)
            {
                ui.lines.MovePen(x+2,y+i);
                ui.lines.DrawLine(x+2+i*.88f,y+i);
            }
        }
    }
    ui.lines.End();
}
