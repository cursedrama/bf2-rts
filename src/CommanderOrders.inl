// Included inside namespace Commander after Ground().
struct Order
{
    bool active=false, pending=false;
    unsigned id=0;
    int team=0;
    PblVector3 goal;
    float deadline=0, lastProgress=0, best=0;
    bool retried=false;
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
        who->mVehicle || who->mRemote || !who->mUnit) return nullptr;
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

// The controller calls this in place of its autonomous decision for this update.
// Leave path following and avoidance to BF2's normal low-level update.
bool Move(UnitController* bot)
{
    if (!activeOrders || NetGame::IsEnabled() || !bot->GetMe() || !bot->GetMe()->GetGameObject()) return false;
    auto* unit=bot->GetMe();
    auto* o=lookup(identity(unit));
    if (!o) return false;
    auto* player=NetGame::GetLocalPlayer(0);
    const PblVector3 delta=o->goal-unit->GetMatrix().GetTranslation();
    const float d2=delta.x*delta.x+delta.z*delta.z;
    const float now=GameLoop::GetMissionTime();
    const float distance=sqrtf(d2);
    if (o->pending || distance<o->best-.5f)
    {
        o->best=distance;
        o->lastProgress=now;
    }
    const bool commanderUnit=Extra(unit->GetCharacter());
    const bool stalled=now-o->lastProgress>(commanderUnit && !o->retried ? 1.f : 4.f);
    if (friendly(unit->GetCharacter(),player)!=unit || player->GetTeamNumber()!=o->team ||
        now>=o->deadline || d2<=2.25f || (stalled && o->retried))
    {
        LOG(LogRender, Inform, "Commander: order ended id=%u remaining=%.2f", o->id, sqrtf(d2));
        o->active=false;
        --activeOrders;
        bot->GetLowLevel().SetNavigator_Stationary();
        return false;
    }
#ifdef BF2_COMMANDER_SMOKE
    if (NetGame::GetTurnNumber()%30==0) LOG(LogRender, Inform, "Commander: progress id=%u distance=%.2f",o->id,sqrtf(d2));
#endif
    if (stalled)
    {
        o->retried=true;
        o->pending=true;
        o->lastProgress=now;
        LOG(LogRender, Inform, "Commander: retry path id=%u",o->id);
    }
    if (o->pending)
    {
        if (o->retried && commanderUnit)
            bot->GetLowLevel().SetNavigator_GotoDirect(o->goal,false,false);
        else bot->GetLowLevel().SetNavigator_Goto(o->goal,nullptr,false,false);
        o->pending=false;
        LOG(LogRender, Inform, "Commander: path id=%u distance=%.2f",o->id,sqrtf(d2));
    }
    return true;
}

static bool issue(PblVector3 hit, int team)
{
    const float now=GameLoop::GetMissionTime();
    int available=0;
    for (auto& o:orders)
    {
        if (o.active && o.deadline<=now) { o.active=false; --activeOrders; }
        if (!o.active || selected.find(o.id)>=0) ++available;
    }
    if (!selected.count || available<selected.count) return false;
    for (int i=0;i<selected.count;i++)
    {
        Order* o=lookup(selected.ids[i]);
        if (!o) for (auto& slot:orders) if (!slot.active) {o=&slot; break;}
        if (!o) return false;
        const auto pos=offset(i,selected.count);
        o->goal=hit;
        o->goal.x+=pos.x;
        o->goal.z+=pos.y;
        o->goal.y=Ground(o->goal.x,o->goal.z);
        o->team=team;
        o->id=selected.ids[i];
        if (!o->active) ++activeOrders;
        o->active=o->pending=true;
        o->deadline=now+45;
        o->retried=false;
    }
    LOG(LogRender, Inform, "Commander: move %d to %.1f %.1f",selected.count,hit.x,hit.z);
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
static Overlay* hud;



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
        hud=new Overlay;
        cursor={w/2,h/2};
        lastButtons=buttons;
    }
    if (!(buttons&4))
    {
        cursor.x=Clamp(cursor.x+mouse->m_dX,0.f,w-1);
        cursor.y=Clamp(cursor.y+mouse->m_dY,0.f,h-1);
    }
    struct Candidate { unsigned id; Point pixel; };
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
        if (n<96 && project(camera,unit->GetMatrix().GetTranslation()+PblVector3(0,1,0),w,h,p))
            shown[n++]={id,p};
    }
    for (int i=selected.count-1;i>=0;--i) if (!valid[i]) selected.remove(i);
#ifdef BF2_COMMANDER_SMOKE
    buttons=0;
    if (testStep==332) { cursor={w*.49f,h*.39f}; buttons=2; }
    if (testStep==360 || testStep==390 || testStep==420 || testStep==470) { cursor={w/2-120,h-108}; buttons=1; }
    if (testStep==362) { cursor={w*.32f,h*.32f}; buttons=1; }
    if (testStep==392) { cursor={w*.64f,h*.64f}; buttons=1; }
    if (testStep==472) { cursor={w*.63f,h*.28f}; buttons=1; }
    if (testStep==300) { cursor={w/2+24,h-108}; buttons=1; }
    if (testStep==302) { cursor={w*.62f,h*.48f}; buttons=1; }
    if (testStep==304) buttons=2;
    if (testStep==315 || testStep==335) { cursor={w/2+(testStep==315?-120.f:24.f),h-108}; buttons=1; }
    if (testStep>=316 && testStep<=326) cursor={w*.40f,h*.5f};
    if (testStep>=336 && testStep<=346) cursor={w*.50f,h*.30f};
    if (testStep==326 || testStep==346) buttons=1;
#endif
    unsigned press=buttons&~lastButtons;
    unsigned release=lastButtons&~buttons;
    lastButtons=buttons;
    if (supplyInput(camera,player,keys,w,h,press,release,testStep)) { press=release=0; dragging=false; }
    if (press&1) { anchor=cursor; dragging=true; }
    int nearest=-1;
    float best=18.f*18.f;
    for (int i=0;i<n;++i)
    {
        const float d=shown[i].pixel.squared(cursor);
        if (d<best) { nearest=i; best=d; }
    }
    if ((release&1) && dragging)
    {
        const bool shift=keys->IsKeyDown(DIK_LSHIFT)||keys->IsKeyDown(DIK_RSHIFT);
        if (!shift) selected.count=0;
        if (anchor.squared(cursor)>36)
        {
            for (int i=0;i<n;i++) if (shown[i].pixel.inside(anchor,cursor)) selected.add(shown[i].id);
        }
        else if (nearest>=0) selected.add(shown[nearest].id,shift);
        LOG(LogRender, Inform, "Commander: selected %d",selected.count);
        dragging=false;
    }
    const float now=GameLoop::GetMissionTime();
    if ((press&2) && !dragging)
    {
        PblVector3 hit;
        rejected=!selected.count || !terrain(camera,w,h,hit) || !issue(hit,player->GetTeamNumber());
        feedbackUntil=now+.45f;
    }
    auto& ui=*hud;
    ui.group.Enable(true);
    ui.lines.Begin();
    // Each separate path adds two transparent bridge vertices. At most 96 markers
    // plus twelve routes, a rectangle and cursor, within RedVectorElement's 1024.
    for (int i=0;i<n;i++)
    {
        const auto& item=shown[i];
        const bool picked=selected.find(item.id)>=0;
        if (picked) ui.color(80,255,110);
        else if (i==nearest) ui.color(255,234,96);
        else ui.color(100,210,255);
        ui.marker(item.pixel,picked?10.f:i==nearest?8.f:4.f);
        auto* o=picked?lookup(item.id):nullptr;
        Point dest;
        if (o && project(camera,o->goal,w,h,dest))
        {
            ui.color(255,202,60);
            ui.lines.MovePen(item.pixel.x,item.pixel.y);
            ui.lines.DrawLine(dest.x,dest.y);
            ui.marker(dest,5);
        }
    }
    if (!Supply::placing) drawPosts(ui,camera,player->GetTeamNumber(),w,h);
    else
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
                const auto pos=slot(target,i,placing==2?4.f:1.6f);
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
    for (int pass=0; pass<3; ++pass)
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
