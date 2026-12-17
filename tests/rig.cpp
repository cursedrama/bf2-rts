#include "../src/CommanderRig.h"
#include <cassert>
#include "../src/CommanderSelection.h"
#include "../src/CommanderSupply.h"
int main()
{
    using namespace Commander;
    Request item;
    assert(!item.begin(1,4,1,-1));
    assert(item.begin(1,4,1,2));
    assert(!item.begin(1,4,2,1) && item.choice==2);
    Request squad;
    Request vehicle;
    assert(!squad.begin(0,4,0));
    assert(!vehicle.begin(2,0,0));
    assert(squad.begin(1,4,10));
    assert(vehicle.begin(1,1,10));
    assert(!vehicle.begin(2,1,12));
    assert(vehicle.valid(1,14) && !vehicle.valid(1,15));
    assert(!vehicle.valid(2,11));
    vehicle.cancel();
    assert(!vehicle.pending() && squad.pending());
    assert(vehicle.begin(2,1,20));
    vehicle.delivered();
    assert(!vehicle.pending());
    for(int i=0;i<4;++i) squad.delivered();
    assert(!squad.pending() && squad.remaining==0);
    assert(extraCapacity(63,200)==16);
    assert(extraCapacity(593,100)==4);
    assert(extraCapacity(600,100)==0);
    assert(extraCapacity(100,3)==0);
    for(int tanks=1;tanks<Selection::capacity;++tanks)
    {
        const int foot=Selection::capacity-tanks;
        for(int i=0;i<tanks;++i)
        {
            Point a=formation(true,i,tanks,foot);
            for(int j=0;j<i;++j) assert(a.squared(formation(true,j,tanks,foot))>=100);
            for(int j=0;j<foot;++j) assert(a.squared(formation(false,j,tanks,foot))>=64);
        }
    }
    CommanderRig r;
    r.tilt(1000);
    assert(r.pitch == 1.48f);
    r.tilt(-1000);
    assert(r.pitch == 0.42f);
    Point p{50,20};
    assert(p.inside({100,0},{0,50}));
    assert(!p.inside({10,10},{40,30}));
    assert(p.squared({47,16}) == 25);
    Selection group;
    group.add(10);
    group.add(10);
    assert(group.count==1);
    group.add(10,true);
    assert(group.count==0);
    for (unsigned i=1;i<=20;++i) group.add(i);
    assert(group.count==12);
    group.remove(3);
    assert(group.find(4)==-1 && group.find(12)==3);
    for(int n=1;n<=Selection::capacity;++n)
        for(int i=0;i<n;++i)
            for(int j=0;j<i;++j)
                assert(offset(i,n).squared(offset(j,n))>=9);

    r.toggle(true, false, false);
    r.toggle(true, true, false);
    assert(!r.active);
    r.toggle(false, true, false);
    for (int i = 0; i < 10; ++i) {
        r.toggle(true, true, false);
        r.toggle(true, true, false);
        assert(r.active);
        r.toggle(false, true, false);
        r.toggle(true, true, true);
        assert(!r.active && r.waitForRelease);
        r.toggle(false, true, false);
        assert(!r.waitForRelease);
    }
    r.toggle(true, true, false);
    r.toggle(false, false, false);
    assert(!r.active);
    r.pan(0.05f, 1, 0, 0, 0);
    assert(r.z < 0 && r.x == 0);
    r.pan(0.05f, 0, 1, 0, 0);
    assert(r.x > 0);
    for (int i=0;i<50;i++) r.pan(0,0,0,0,120);
    assert(r.distance == 12);
    for (int i=0;i<50;i++) r.pan(0,0,0,0,-120);
    assert(r.distance == 145);
    r.pan(0,0,0,100,0);
    assert(r.yaw == -0.5f);
}
