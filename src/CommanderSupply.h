#pragma once

namespace Commander {
struct Request
{
    int team=0, remaining=0, choice=0;
    float deadline=0;
    bool pending() const { return remaining>0; }
    bool begin(int side,int count,float now,int item=0)
    {
        if (pending() || side<1 || side>2 || count<1 || item<0) return false;
        team=side; choice=item; remaining=count; deadline=now+5;
        return true;
    }
    bool valid(int side,float now) const
    {
        return pending() && side==team && now<deadline;
    }
    void delivered() { if (pending()) --remaining; }
    void cancel() { remaining=0; }
};

constexpr int fleetLimit=4;
constexpr int infantryLimit=12;
constexpr int rosterLimit=infantryLimit+fleetLimit;
inline int extraCapacity(int nativeCount,int memberRoom)
{
    int room=600-nativeCount;
    if (room>memberRoom) room=memberRoom;
    return room<4?0:room>=rosterLimit?rosterLimit:room-room%4;
}
}
