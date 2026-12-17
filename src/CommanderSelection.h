#pragma once
#include <cmath>

namespace Commander
{
struct Point
{
    float x = 0, y = 0;
    float squared(Point b) const
    {
        return (x-b.x)*(x-b.x) + (y-b.y)*(y-b.y);
    }
    bool inside(Point a, Point b) const
    {
        return (x-a.x)*(x-b.x) <= 0 && (y-a.y)*(y-b.y) <= 0;
    }
};

struct Selection
{
    static constexpr int capacity = 12;
    unsigned ids[capacity]{};
    int count = 0;

    int find(unsigned id) const
    {
        for (int i=0; i<count; ++i) if (ids[i]==id) return i;
        return -1;
    }
    void remove(int i) { ids[i] = ids[--count]; }
    void add(unsigned id, bool toggle=false)
    {
        const int i=find(id);
        if (i>=0) { if (toggle) remove(i); }
        else if (count<capacity) ids[count++]=id;
    }
};

// Center the last row independently when the selection is incomplete.
inline Point offset(int index, int count)
{
    const int columns=int(std::ceil(std::sqrt(float(count))));
    const int rows=(count+columns-1)/columns;
    const int row=index/columns;
    const int width=row==rows-1 ? count-row*columns : columns;
    return {3.f*(index%columns-(width-1)*0.5f), 3.f*(row-(rows-1)*0.5f)};
}

inline Point formation(bool vehicle,int index,int vehicles,int infantry)
{
    Point p=offset(index,vehicle?vehicles:infantry);
    if (vehicle)
    {
        p.x*=3.5f; p.y*=3.5f;
        if (infantry) p.y-=4.f+5.25f*(std::ceil(std::sqrt(float(vehicles)))-1);
    }
    else if (vehicles) p.y+=4.f+1.5f*(std::ceil(std::sqrt(float(infantry)))-1);
    return p;
}
}
