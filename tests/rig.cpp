#include "../src/CommanderRig.h"
#include <cassert>
#include "../src/CommanderSelection.h"
#include "../src/CommanderSupply.h"
int main()
{
    using namespace Commander;
    Request squad;
    assert(!squad.begin(-1,42,1,4,0));
    assert(!squad.begin(0,42,0,4,0));
    assert(squad.begin(0,42,1,4,10));
    assert(!squad.begin(1,43,2,4,15));
    assert(squad.valid(1,42,69) && !squad.valid(1,42,70));
    assert(!squad.valid(2,42,20) && !squad.valid(1,43,20));
    for(int i=0;i<4;++i) squad.delivered();
    assert(!squad.pending() && squad.remaining==0);
    assert(squad.begin(1,43,2,1,80));
    squad.cancel();
    assert(!squad.valid(2,43,81));
    assert(reserveTroops(12,16,89,false));
    assert(!reserveTroops(11,16,89,false));
    assert(!reserveTroops(12,16,90,false));
    assert(!reserveTroops(12,16,89,true));
    assert(!reserveTroops(7,10,1,false));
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
