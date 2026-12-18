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
    static constexpr int rows=17;
    RedBitmapElement back[rows];
    RedTextElement labels[rows];
    RedScreenGroupElement group;
    char text[rows][96]{};
    int status=0;
    bool overHud=false;
    unsigned captured=0,pressedAction=0;
    void resetPointer()
    {
        UiSystem::CommanderPressed(status,pressedAction,false);
        captured=pressedAction=0;
        overHud=false;
    }

    unsigned pointer(float w,float h,unsigned press,unsigned release,bool& blocked)
    {
        unsigned hit=0,action=0;
        overHud=status && UiSystem::CommanderPointer(status,cursor.x,cursor.y,w,h,hit);
        if (overHud)
        {
            captured|=press;
            if (press&1)
            {
                pressedAction=hit;
                UiSystem::CommanderPressed(status,pressedAction,true);
            }
        }
        blocked=overHud || captured;
        if (release&1)
        {
            if (overHud && hit==pressedAction) action=hit;
            UiSystem::CommanderPressed(status,pressedAction,false);
            pressedAction=0;
        }
        captured&=~release;
        return action;
    }
    int lastSelected=-1,lastTroops=-1,lastVehicles=-1;
    const char* lastFaction=nullptr;

    void updateStatus(const char* faction,int count,int troops,int vehicles)
    {
        if (!status) return;
        if (lastFaction!=faction)
        {
            unsigned short name[24]={};
            for(int i=0;faction[i] && i<23;i++) name[i]=(unsigned char)faction[i];
            UiSystem::SetText(status,"faction",name);
            lastFaction=faction;
        }
        if (lastSelected!=count) UiSystem::SetNumber(status,"selected",count);
        if (lastTroops!=troops) UiSystem::SetNumber(status,"troops",troops);
        if (lastVehicles!=vehicles) UiSystem::SetNumber(status,"vehicles",vehicles);
        lastSelected=count; lastTroops=troops; lastVehicles=vehicles;
        UiSystem::Show(status,true);
    }
    void set(const char* key,const char* value)
    {
        unsigned short buf[128]={};
        for (int i=0;value[i] && i<127;i++) buf[i]=(unsigned char)value[i];
        UiSystem::SetText(status,key,buf);
    }

    void selection(Character* player)
    {
        if (!status) return;
        int units=0,armor=0,attacking=0,moving=0;
        float total=0;
        const unsigned short* name=nullptr;
        for (int i=0;i<Character::sCharacterLimit && units<selected.count;i++)
        {
            auto* c=Character::GetPtr(i);
            auto* unit=friendly(c,player);
            if (!unit || selected.find(identity(unit))<0) continue;
            GameObject* obj=unit->GetGameObject();
            name=obj->GetGameObjectClass()->mLabel;
            if (c->mVehicle) ++armor;
            if (obj->GetMaxHealth()>0)
                total+=Clamp(obj->mCurHealth/obj->GetMaxHealth(),0.f,1.f);
            if (auto* order=lookup(identity(unit)))
            {
                if (order->focus) ++attacking;
                else ++moving;
            }
            ++units;
        }
        int hp=units?int(total*100/units+.5f):0;
        UiSystem::SetNumber(status,"health",hp);
        UiSystem::SetBool(status,"low",hp<35);
        if (!units)
        {
            set("unitname","No units selected");
            set("composition","Click a friendly unit");
            set("condition","Drag to select a group");
            set("orders","Shift + click to add units");
            return;
        }
        char buf[80];
        if (units==1 && name && *name) UiSystem::SetText(status,"unitname",name);
        else
        {
            snprintf(buf,sizeof(buf),"%d selected",units);
            set("unitname",buf);
        }
        snprintf(buf,sizeof(buf),"Infantry   %d      Vehicles   %d",units-armor,armor);
        set("composition",buf);
        snprintf(buf,sizeof(buf),"%s   %d%%",units==1?"Health":"Average health",hp);
        set("condition",buf);
        if (attacking || moving) snprintf(buf,sizeof(buf),"Moving   %d      Attacking   %d",moving,attacking);
        else snprintf(buf,sizeof(buf),"Right-click to move or attack");
        set("orders",buf);
    }

    SupplyPanel()
    {
        status=UiSystem::Open("commander.rml","bf2_commander");
        LOG(LogRender,Inform,"Commander status document=%d",status);
        if (status) return;
        group.Enable(true);
        group.SetZOrder(0);
        for(int i=0;i<rows;i++)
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
        if (status) { UiSystem::Close(status); return; }
        group.RemoveFromRedScreen();
        for(int i=0;i<rows;i++)
        {
            group.RemoveElement(&labels[i]);
            group.RemoveElement(&back[i]);
        }
    }
    void show(int i,bool enabled)
    {
        labels[i].Enable(enabled);
        back[i].Enable(enabled);
    }
    void row(int i,const char* label,float x,float y,float width,bool hover,bool ready)
    {
        if (status) return;
        show(i,true);
        if (strcmp(text[i],label))
        {
            snprintf(text[i],sizeof(text[i]),"%s",label);
            labels[i].SetText(text[i],true);
        }
        labels[i].SetIntercharacterSpacing(0);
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
                        unsigned press,unsigned release,int testStep,bool overUnit,bool blocked,unsigned clicked)
{
    using namespace Supply;
    int team=player->GetTeamNumber();
    if (blocked) { if (release&1) consumedClick=false; press=release=0; }
    const bool native=!panel->status;
    if (native) panel->group.Enable(true);
    if (!post(chosen,team)) chosen=-1;
    float left=w*.5f-330, top=h-157;
    auto* side=player->GetTeamPtr();
    int classes[12],size=0;
    for(int i=0;i<side->GetClassCount() && size<12;++i)
        if (isInfantry(side,i)) classes[size++]=i;
    if (catalogueTeam!=team)
    {
        catalogueTeam=team;
        squadChoice=size?classes[0]:-1;
        vehiclesOnly=false; vehiclePage=vehicleChoice=page=placing=0;
        received=0;
    }
    if (!isInfantry(side,squadChoice)) squadChoice=size?classes[0]:-1;
    if (page*6>=size) page=0;
    const int readyVehicles=fleetFree()<available(team,true)?fleetFree():available(team,true);
    int vehicleCount=0;
    while (modelFor(team,vehicleCount)) ++vehicleCount;
    if (vehiclePage*8>=vehicleCount) vehiclePage=0;
    const bool open=!folded && !placing;
    const float head=top-(open?132:33);
    const bool over=blocked || (native && cursor.inside({left,head},{left+660,top+64}));
    int hover=-1;
    const float widths[]={134,150,132,124,108};
    float x=left;
    for(int i=0;i<5;i++)
    {
        if (cursor.inside({x,top+33},{x+widths[i],top+63})) hover=i;
        x+=widths[i]+3;
    }
    unsigned hot=(keys->IsKeyDown(DIK_P)?1:0)|(keys->IsKeyDown(DIK_I)?2:0)|
        (keys->IsKeyDown(DIK_V)?4:0)|(keys->IsKeyDown(DIK_R)?8:0)|(keys->IsKeyDown(DIK_X)?16:0);
    if (keys->IsKeyDown(DIK_B)) hot|=32;
    for (int k=0;k<8;++k) if (keys->IsKeyDown(DIK_1+k)) hot|=64u<<k;
    if (clicked==32768) clicked=2;
    if (clicked==65536) clicked=4;
    if (clicked==131072) clicked=16;
    if (keys->IsKeyDown(DIK_H)) hot|=1048576;
    if (keys->IsKeyDown(DIK_N)) hot|=16384;
    unsigned action=clicked | (hot & ~heldKeys);
    heldKeys=hot;
    if (action&1048576) action|=(vehiclesOnly && open)?524288:262144;
    if (autoSelect) { autoSelect=false; selectRecruits(player); }
    if (newVehicle)
    {
        selected.count=0;
        selected.add(newVehicle);
        newVehicle=0;
    }
    const bool aiming=placing!=0;
    if (press&1)
    {
        consumedClick=over;
        if (over && hover>=0) action|=1u<<hover;
        if (!over && !aiming && !overUnit)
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

    if (action&(262144|524288))
    {
        vehiclesOnly=(action&262144)!=0;
        folded=false;
        placing=0;
    }
    const bool more=vehiclesOnly?vehicleCount>8:size>6;
    int& currentPage=vehiclesOnly?vehiclePage:page;
    // Retain the original controls only when the RmlUi document could not open.
    if (native) for(int i=6;i<SupplyPanel::rows;++i) panel->show(i,false);
    char title[80];
    snprintf(title,sizeof(title),"%s    %d infantry    %d vehicles",factionName(side->GetSide()),available(team),modelFor(team,0)?readyVehicles:0);
    panel->row(6,title,left,head,414,false,true);
    bool next=cursor.inside({left+417,head},{left+523,head+30});
    bool fold=cursor.inside({left+526,head},{left+660,head+30});
    panel->row(7,more && open?(currentPage?"< Prev":"Next >"):vehiclesOnly?"Vehicles":"Squad x4",left+417,head,106,next && more && open,more);
    panel->row(8,placing?"RMB Cancel":open?"B Hide":"B Catalogue",left+526,head,134,fold && !placing,true);
    if (open && ((native && next && (press&1)) || (action&16384)) && more) currentPage=1-currentPage;
    if (placing && (action&32)) { placing=0; folded=false; }
    else if (!placing && ((action&32) || (native && fold && (press&1)))) folded=!folded;
    for(int k=0;k<8;++k)
    {
        const bool armor=vehiclesOnly || k>=6;
        const int index=vehiclesOnly?vehiclePage*8+k:armor?k-6:page*6+k;
        const auto* item=armor?modelFor(team,index):nullptr;
        const int cls=!armor && index<size?classes[index]:-1;
        const bool exists=armor?item!=nullptr:cls>=0;
        const bool ready=exists && (armor?readyVehicles && !vehicle.pending():available(team)>=4 && !infantry.pending());
        const float width=k>=6?328.f:218.f;
        const float px=left+(k>=6?(k-6)*331.f:(k%3)*221.f);
        const float py=head+33*(1+k/3);
        const bool inside=native && open && cursor.inside({px,py},{px+width,py+30});
        if (exists && ((action&(64u<<k)) || (inside && (press&1))))
        {
            if (armor) { vehicleChoice=index; action|=4; }
            else { squadChoice=cls; action|=2; }
        }
        if (native && !open) continue;
        char label[64];
        const bool current=armor?vehicleChoice==index:squadChoice==cls;
        if (!exists) snprintf(label,sizeof(label),"%s",armor && !index?"No vehicle loaded":"");
        else if (armor) snprintf(label,sizeof(label),"%d  %s   + driver",k+1,item->label);
        else snprintf(label,sizeof(label),"%d  Infantry %d",k+1,cls+1);
        if (!native)
        {
            char key[16];
            snprintf(key,sizeof(key),"item%d",k+1);
            if (cls>=0 && side->GetClassPtr(cls)->mLabel)
                UiSystem::SetText(panel->status,key,side->GetClassPtr(cls)->mLabel);
            else if (item)
            {
                snprintf(label,sizeof(label),"%s",item->label);
                panel->set(key,label);
            }
            else panel->set(key,exists?label+3:"Unavailable");
            snprintf(key,sizeof(key),"chosen%d",k+1);
            UiSystem::SetBool(panel->status,key,current && exists);
            snprintf(key,sizeof(key),"ready%d",k+1);
            UiSystem::SetBool(panel->status,key,ready);
            continue;
        }
        const int row=9+k;
        panel->row(row,label,px,py,width,inside || (current && exists),ready);
        auto& text=panel->labels[row];
        if (cls>=0 && side->GetClassPtr(cls)->mLabel)
        {
            const auto* name=side->GetClassPtr(cls)->mLabel;
            unsigned short value[64]={static_cast<unsigned short>('1'+k),' ',' '};
            int len=3;
            while (*name && len<63) value[len++]=*name++;
            text.SetText(value,true);
            const float scale=len>19?14.f/len:.74f;
            text.SetTextScale(scale,scale);
        }
    }
    if (action&1) cycle(team);
    if (action&2)
    {
        if (!size) notify("No infantry loaded");
        else if (infantry.pending()) notify("Already queued");
        else if (available(team)<4) notify("Need 4 free RTS slots");
        else placing=1;
    }
    else if (action&4)
    {
        if (vehicle.pending()) notify("Already queued");
        else if (!modelFor(team,vehicleChoice)) notify("No supported vehicle loaded");
        else if (!available(team,true)) notify("No driver available");
        else if (!fleetFree()) notify("Vehicle limit reached");
        else placing=2;
    }
    if (action&8) selectRecruits(player);
    if ((action&16) || (aiming && (press&2)))
    {
        if (placing) { placing=0; notify("Placement cancelled"); }
        else { infantry.cancel(); vehicle.cancel(); notify("Queue cleared"); }
    }
    const auto* model=modelFor(team,vehicleChoice);
    if (placing)
    {
        validDrop=!over && (placing==1 ? available(team)>=4 : model && readyVehicles) &&
            terrain(camera,w,h,preview) && allowedDrop(preview,placing==2,model?model->radius:4.f);
        if (!over && (press&1))
        {
            consumedClick=true;
            if (validDrop) request(placing==2,team);
            else notify("Blocked");
        }
    }
    char caption[96],a[40],b[40];
    if (infantry.pending()) snprintf(a,sizeof(a),"I %d/4",received);
    else snprintf(a,sizeof(a),"I x4 (%d)",available(team));
    if (model) snprintf(b,sizeof(b),"V Veh (%d)",readyVehicles);
    else snprintf(b,sizeof(b),"V N/A");
    snprintf(caption,sizeof(caption),"SANDBOX   Vehicle   %s",model?model->label:"Unavailable");
    if (placing) snprintf(caption,sizeof(caption),"%s  %s  RMB cancel",
        placing==2 && model?model->label:"SQUAD", over?"Aim on terrain":validDrop?"LMB deploy":"Blocked");
    else if (GameLoop::GetMissionTime()<until) snprintf(caption,sizeof(caption),"SANDBOX   %s",message);

    if (Detached() && !placing && GameLoop::GetMissionTime()>=until)
        snprintf(caption,sizeof(caption),"COMMAND   F6 Deploy   Vehicle   %s",model?model->label:"N/A");
    panel->row(0,caption,left,top,660,false,true);
    const char* names[]={"P Next CP",a,b,"R Select","X Cancel"};
    const bool ready[]={true,size && !infantry.pending() && available(team)>=4,model && readyVehicles && !vehicle.pending(),received>0,placing||infantry.pending()||vehicle.pending()};
    if (!native)
    {
        int doc=panel->status;
        UiSystem::SetBool(doc,"expanded",!folded && !placing);
        UiSystem::SetBool(doc,"pages",more);
        UiSystem::SetBool(doc,"garage",vehiclesOnly);
        panel->set("page",currentPage?"<  2 / 2":"1 / 2  >");
        if (infantry.pending() && !placing)
            snprintf(caption,sizeof(caption),"Deploying squad   %d / 4",received);
        panel->set("notice",caption);
        UiSystem::SetBool(doc,"squadready",ready[1]);
        UiSystem::SetBool(doc,"motorready",ready[2]);
        UiSystem::SetBool(doc,"recruits",ready[3]);
        UiSystem::SetBool(doc,"cancel",ready[4]);
    }
    x=left;
    for(int i=0;i<5;i++)
    {
        panel->row(i+1,names[i],x,top+33,widths[i],hover==i,ready[i]);
        x+=widths[i]+3;
    }

    const bool captured=blocked || aiming || placing || consumedClick || (over && !dragging);
    if (release&1) consumedClick=false;
#ifdef BF2_COMMANDER_SMOKE
    if (testStep>=68 && testStep<=115 && (clicked || testStep==74))
        LOG(LogRender,Inform,"Fleet tab step=%d action=%u garage=%d page=%d count=%d",testStep,clicked,vehiclesOnly,vehiclePage,vehicleCount);
    if (testStep>=40 && testStep<=58)
        LOG(LogRender,Inform,"C4.2 step=%d over=%d blocked=%d click=%u placing=%d folded=%d",testStep,panel->overHud,blocked,clicked,placing,folded);
#endif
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
