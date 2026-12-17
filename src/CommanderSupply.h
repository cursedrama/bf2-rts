#pragma once

namespace Commander {
struct Request
{
    int post=-1, team=0, remaining=0;
    unsigned handle=0;
    float deadline=0;
    bool pending() const { return remaining>0; }
    bool begin(int index,unsigned serial,int side,int count,float now)
    {
        if (pending() || index<0 || side<1 || side>2 || count<1) return false;
        post=index; handle=serial; team=side; remaining=count; deadline=now+60;
        return true;
    }
    bool valid(int owner,unsigned serial,float now) const
    {
        return pending() && owner==team && handle==serial && now<deadline;
    }
    void delivered() { if (pending()) --remaining; }
    void cancel() { remaining=0; }
};

constexpr int rosterLimit=12;
inline int extraCapacity(int nativeCount,int memberRoom)
{
    int room=600-nativeCount;
    if (room>memberRoom) room=memberRoom;
    return room<4?0:room>=rosterLimit?rosterLimit:room-room%4;
}
}
