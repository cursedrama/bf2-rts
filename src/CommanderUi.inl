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
            const auto& id=hit->GetId();
            if (id=="catalogue") action=32;
            if (id=="squad") action=2;
            if (id=="vehicle") action=4;
            if (id=="cancel") action=16;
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
        const char* id=action==32?"catalogue":action==2?"squad":action==4?"vehicle":"cancel";
        if (auto* button=doc->pDocument->GetElementById(id))
            button->SetPseudoClass("active",down);
    }
    catch (const std::bad_alloc&) { Abandon(kHeapFull); }
}
