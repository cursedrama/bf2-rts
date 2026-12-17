// Included inside Commander. All panel positions are in back-buffer pixels.
namespace Supply
{
static void cycle(int team)
{
    for (int i=1;i<=16;i++)
    {
        const int index=(chosen+i)%16;
        if (auto* cp=post(index,team))
        {
            chosen=index;
            const auto pos=cp->GetMatrix()[3];
            rig.x=pos.x; rig.z=pos.z;
            return;
        }
    }
    chosen=-1;
}

static void selectRecruits(Character* player)
{
    selected.count=0;
    for(int i=0;i<Character::sCharacterLimit;i++)
    {
        auto* unit=friendly(Character::GetPtr(i),player);
        if (!unit) continue;
        for(int j=0;j<received;j++) if(identity(unit)==recruits[j]) selected.add(recruits[j]);
    }
    notify(selected.count?"Squad selected":"No deployed troops available");
}
}

struct SupplyPanel
{
    RedBitmapElement back[6];
    RedTextElement labels[6];
    RedScreenGroupElement group;
    char text[6][96]{};
    SupplyPanel()
    {
        group.Enable(true);
        group.SetZOrder(0);
        for(int i=0;i<6;i++)
        {
            labels[i].SetFont("systemfont");
            labels[i].SetTextScale(.82f,.82f);
            labels[i].SetZOrder(0);
            labels[i].Enable(true);
            group.AddElement(&labels[i]);
            back[i].Init();
            back[i].SetZOrder(1);
            back[i].Enable(true);
            group.AddElement(&back[i]);
        }
        group.AddToRedScreen();
    }
    ~SupplyPanel()
    {
        group.RemoveFromRedScreen();
        for(int i=0;i<6;i++)
        {
            group.RemoveElement(&labels[i]);
            group.RemoveElement(&back[i]);
        }
    }
    void row(int i,const char* label,float x,float y,float width,bool hover,bool ready)
    {
        if (strcmp(text[i],label))
        {
            snprintf(text[i],sizeof(text[i]),"%s",label);
            labels[i].SetText(text[i],true);
        }
        labels[i].SetPosition(PblVector3(x+9,y+5,0));
        back[i].SetRect(x,y,x+width,y+30);
        auto& c=back[i].m_color;
        c.r=hover?28:8; c.g=hover?93:35; c.b=hover?111:51; c.a=235;
        auto& ink=labels[i].m_color;
        ink.r=ready?218:155; ink.g=ready?252:167; ink.b=ready?255:176; ink.a=255;
    }
};

static SupplyPanel* panel;
static bool consumedClick;

static bool supplyInput(RedCamera* camera,Character* player,RedKeyboard* keys,float w,float h,
                        unsigned press,unsigned release,int testStep)
{
    using namespace Supply;
    int team=player->GetTeamNumber();
    if (!panel) panel=new SupplyPanel;
    panel->group.Enable(true);
    if (!post(chosen,team)) chosen=-1;
    float left=w*.5f-330, top=h-157;
    const bool over=cursor.inside({left,top},{left+660,top+64});
    int hover=-1;
    const float widths[]={134,150,132,124,108};
    float x=left;
    for(int i=0;i<5;i++)
    {
        if (cursor.inside({x,top+33},{x+widths[i],top+63})) hover=i;
        x+=widths[i]+3;
    }
    const unsigned hot=(keys->IsKeyDown(DIK_P)?1:0)|(keys->IsKeyDown(DIK_I)?2:0)|
        (keys->IsKeyDown(DIK_V)?4:0)|(keys->IsKeyDown(DIK_R)?8:0)|(keys->IsKeyDown(DIK_X)?16:0);
    unsigned action=hot & ~heldKeys;
    heldKeys=hot;
    if (autoSelect) { autoSelect=false; selectRecruits(player); }
    const bool aiming=placing!=0;
    if (press&1)
    {
        consumedClick=over;
        if (over && hover>=0) action|=1u<<hover;
        if (!over && !aiming)
        {
            for(int i=0;i<16;++i)
            {
                auto* cp=post(i,team);
                Point pixel;
                if (cp && project(camera,cp->GetMatrix()[3]+PblVector3(0,5,0),w,h,pixel) &&
                    pixel.squared(cursor)<17*17)
                {
                    chosen=i;
                    consumedClick=true;
                    break;
                }
            }
        }
    }

    if (action&1) cycle(team);
    if (action&2)
    {
        if (infantry.pending()) notify("Already queued");
        else if (available(team)<4) notify("Need 4 free RTS slots");
        else placing=1;
    }
    else if (action&4)
    {
        int best=-1;
        // Prefer the selected source, then another friendly post with capacity.
        for(int i=0;i<16;++i)
        {
            int index=((chosen<0?0:chosen)+i)%16;
            auto* source=post(index,team);
            if (!source) continue;
            int free=0;
            if (!pads(source,team,nullptr,&free)) continue;
            if (best<0) best=index;
            if (free) { best=index; break; }
        }
        if (vehicle.pending()) notify("Already queued");
        else if (best<0) notify("No friendly vehicle pad");
        else { chosen=best; placing=2; }
    }
    if (action&8) selectRecruits(player);
    if ((action&16) || (aiming && (press&2)))
    {
        if (placing) { placing=0; notify("Placement cancelled"); }
        else { infantry.cancel(); vehicle.cancel(); notify("Queue cleared"); }
    }
    auto* cp=post(chosen,team);
    if (placing)
    {
        validDrop=!over && (placing==1 ? available(team)>=4 : cp && pads(cp,team)) &&
            terrain(camera,w,h,preview) && allowedDrop(preview,placing==2);
        if (!over && (press&1))
        {
            consumedClick=true;
            if (validDrop) request(placing==2,team);
            else notify("Blocked");
        }
    }
    int free=0;
    const int total=cp?pads(cp,team,nullptr,&free):0;
    char caption[96],a[40],b[40];
    if (infantry.pending()) snprintf(a,sizeof(a),"I %d/4",received);
    else snprintf(a,sizeof(a),"I x4 (%d)",available(team));
    if (vehicle.pending()) snprintf(b,sizeof(b),"V CP%d wait",vehicle.post+1);
    else snprintf(b,sizeof(b),"V Vehicle");
    if (!cp) snprintf(caption,sizeof(caption),"REINFORCEMENTS   Click a cyan post or press P");
    else snprintf(caption,sizeof(caption),"CP %d   Pads %d/%d free   %s",chosen+1,free,total,
        GameLoop::GetMissionTime()<until?message:!total?"Infantry only":free?"Ready":"Vehicle queue available");
    if (placing) snprintf(caption,sizeof(caption),"%s  %s  RMB cancel",
        placing==2?"VEHICLE":"SQUAD", over?"Aim on terrain":validDrop?"LMB deploy":"Blocked");
    else if (GameLoop::GetMissionTime()<until) snprintf(caption,sizeof(caption),"SANDBOX   %s",message);
    else if (!cp) snprintf(caption,sizeof(caption),"SANDBOX   Choose squad or vehicle");
    panel->row(0,caption,left,top,660,false,true);
    const char* names[]={"P Next CP",a,b,"R Select","X Cancel"};
    const bool ready[]={true,!infantry.pending() && available(team)>=4,!vehicle.pending(),received>0,placing||infantry.pending()||vehicle.pending()};
    x=left;
    for(int i=0;i<5;i++)
    {
        panel->row(i+1,names[i],x,top+33,widths[i],hover==i,ready[i]);
        x+=widths[i]+3;
    }
    const bool captured=aiming || placing || consumedClick || (over && !dragging);
    if (release&1) consumedClick=false;
    return captured;
}

static void drawPosts(Overlay& ui, RedCamera* camera,int team,float w,float h)
{
    for(int i=0;i<16;++i)
    {
        auto* cp=Supply::post(i,team);
        Point p;
        if (!cp || !project(camera,cp->GetMatrix()[3]+PblVector3(0,5,0),w,h,p)) continue;
        if (i==Supply::chosen) ui.color(255,213,80);
        else ui.color(45,250,255);
        auto& lines=ui.lines;
        lines.MovePen(p.x,p.y-16); lines.DrawLine(p.x+16,p.y);
        lines.DrawLine(p.x,p.y+16); lines.DrawLine(p.x-16,p.y); lines.DrawLine(p.x,p.y-16);
    }
}
