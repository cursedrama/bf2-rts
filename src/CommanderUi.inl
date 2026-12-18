// Distinct IDs keep a press on a shortcut from activating its twin on release.
static const struct CommanderButton { const char* id; unsigned action; } commanderButtons[]={
    {"post",1},{"squad",2},{"vehicle",4},{"recruits",8},{"cancel",16},{"catalogue",32},
    {"item1",64},{"item2",128},{"item3",256},{"item4",512},
    {"item5",1024},{"item6",2048},{"item7",4096},{"item8",8192},
    {"garage",262144},{"infantry",524288},{"page",16384},{"repeat",32768},{"motor",65536},{"stop",131072}
};

// Included inside UiSystem. Use the engine's actual layout for picking, including DPI scaling.
bool CommanderPointer(int handle,float x,float y,float width,float height,unsigned& action)
{
    action=0;
    Document* doc=Find(handle);
    if (!doc || !doc->bVisible || !spContext) return false;
    try
    {
        HeapScope scope;
        const auto size=spContext->GetDimensions();
        int px=int(x*size.x/width),py=int(y*size.y/height);
        spContext->ProcessMouseMove(px,py,0);
        auto* hit=spContext->GetElementAtPoint(Rml::Vector2f(float(px),float(py)));
        const bool over=hit && hit->GetOwnerDocument()==doc->pDocument && hit!=doc->pDocument;
        if (over)
        {
            for (const auto& button:commanderButtons)
                if (hit->GetId()==button.id) { action=button.action; break; }
        }
        if (auto* dot=doc->pDocument->GetElementById("pointer"))
        {
            dot->SetProperty("display",over?"block":"none");
            if (over)
            {
                dot->SetProperty(Rml::PropertyId::Left,Rml::Property(float(px-5),Rml::Unit::PX));
                dot->SetProperty(Rml::PropertyId::Top,Rml::Property(float(py-5),Rml::Unit::PX));
            }
        }
        return over;
    }
    catch (const std::bad_alloc&) { Abandon(kHeapFull); return false; }
}

void CommanderPressed(int handle,unsigned action,bool down)
{
    Document* doc=Find(handle);
    if (!doc || !action) return;
    try
    {
        HeapScope scope;
        for (const auto& entry:commanderButtons)
            if (entry.action==action)
                if (auto* button=doc->pDocument->GetElementById(entry.id))
                    button->SetPseudoClass("active",down);
    }
    catch (const std::bad_alloc&) { Abandon(kHeapFull); }
}
